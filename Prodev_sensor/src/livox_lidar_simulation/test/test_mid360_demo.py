# SPDX-License-Identifier: GPL-3.0-only
import os
import subprocess
import time
import unittest

from ament_index_python.packages import get_package_share_path
from launch import LaunchDescription
from launch.actions import IncludeLaunchDescription, SetEnvironmentVariable
from launch.launch_description_sources import PythonLaunchDescriptionSource
import launch_testing.actions
import numpy as np
import rclpy
from rclpy.qos import qos_profile_sensor_data
from rclpy.time import Time
from rosgraph_msgs.msg import Clock
from sensor_msgs.msg import PointCloud2, PointField
from sensor_msgs_py.point_cloud2 import read_points_numpy
from tf2_ros import Buffer, TransformListener
from tf2_sensor_msgs.tf2_sensor_msgs import transform_points


@launch_testing.parametrize('orientation', ['down', 'up'])
def generate_test_description(orientation):
    demo = get_package_share_path('prodev_sensor') / 'launch' / 'mid360_demo.launch.py'
    args = {'gui': 'false'}
    if orientation == 'up':
        args['mount_orientation'] = 'up'
    partition = f'mid360_test_{os.getpid()}_{orientation}'
    return LaunchDescription([
        SetEnvironmentVariable('GZ_PARTITION', partition),
        IncludeLaunchDescription(PythonLaunchDescriptionSource(str(demo)),
                                 launch_arguments=args.items()),
        launch_testing.actions.ReadyToTest(),
    ]), {'orientation': orientation, 'partition': partition}


def control_world(partition, request):
    result = subprocess.run([
        'gz', 'service', '-s', '/world/mid360_test/control', '--reqtype', 'gz.msgs.WorldControl',
        '--reptype', 'gz.msgs.Boolean', '--timeout', '5000', '--req', request,
    ], env={**os.environ, 'GZ_PARTITION': partition}, capture_output=True, text=True,
        check=True, timeout=10)
    if 'data: true' not in result.stdout:
        raise RuntimeError(f'Gazebo rejected {request}: {result.stdout} {result.stderr}')


def reference_directions():
    path = get_package_share_path('prodev_sensor') / 'scan_mode' / 'mid360.csv'
    index, azimuth, zenith = np.loadtxt(path, delimiter=',', skiprows=1, unpack=True)
    np.testing.assert_array_equal(index, np.arange(1, 800001))
    azimuth, zenith = np.deg2rad([azimuth, zenith])
    return np.column_stack((np.sin(zenith) * np.cos(azimuth),
                            np.sin(zenith) * np.sin(azimuth), np.cos(zenith))).reshape(40, 20000, 3)


def project_onto_plane(origin, rays, axis, coordinate):
    component = rays[:, axis]
    distance = np.divide(coordinate - origin[axis], component,
                         out=np.zeros(len(rays)), where=component != 0)
    return distance > 0, origin + distance[:, None] * rays


def angular_cells(points):
    x, y, z = points.T
    azimuth = np.rad2deg(np.arctan2(y, x)) % 360
    elevation = np.rad2deg(np.arctan2(z, np.hypot(x, y))) + 90
    azimuth_bin = np.floor(azimuth * 2).astype(int)
    elevation_bin = np.floor(elevation * 2).astype(int)
    return set((elevation_bin * 720 + azimuth_bin).tolist())


class TestMid360Demo(unittest.TestCase):
    def test_point_cloud_on_stand(self, orientation, partition):
        directions = reference_directions()
        rclpy.init()
        self.addCleanup(rclpy.shutdown)
        node = rclpy.create_node('mid360_test_observer')
        self.addCleanup(node.destroy_node)
        tf = Buffer()
        listener = TransformListener(tf, node)
        self.addCleanup(listener.unregister)
        clouds = []
        last_clock = None

        def clock_received(msg):
            nonlocal last_clock
            last_clock = Time.from_msg(msg.clock).nanoseconds

        node.create_subscription(PointCloud2, '/mid360/points', clouds.append, qos_profile_sensor_data)
        node.create_subscription(Clock, '/clock', clock_received, qos_profile_sensor_data)

        def spin_until(condition, timeout):
            deadline = time.monotonic() + timeout
            while not condition() and time.monotonic() < deadline:
                rclpy.spin_once(node, timeout_sec=0.05)
            return condition()

        self.assertTrue(spin_until(lambda: clouds and last_clock and
                                   tf.can_transform('stand', 'mid360_link', Time()), 45),
                        'Timed out waiting for the running stand, /clock and /mid360/points')
        plate = tf.lookup_transform('stand', 'stand_plate', Time()).transform.translation
        np.testing.assert_allclose([plate.x, plate.y, plate.z], [0, 0, 0.5], atol=1e-6)
        mount = tf.lookup_transform('mid360_mount', 'mid360_link', Time()).transform
        stand = tf.lookup_transform('stand', 'mid360_link', Time()).transform
        sign = -1 if orientation == 'down' else 1
        basis = np.vstack((np.zeros(3), np.eye(3)))
        np.testing.assert_allclose(transform_points(basis, mount), basis + [0, 0, 0.047], atol=1e-6)
        transformed = transform_points(basis, stand)
        origin = transformed[0]
        np.testing.assert_allclose(origin, [0, 0, 0.5 + sign * 0.047], atol=1e-6)
        np.testing.assert_allclose(transformed[1:] - origin, np.diag([1, sign, sign]), atol=1e-6)

        # Reset an already scanning stand. Step from rest to make row 1 observable over DDS.
        control_world(partition, 'pause: true reset: {all: true}')
        spin_until(lambda: False, 0.6)  # Drain pre-reset messages and let discovery settle.
        clouds.clear()
        control_world(partition, 'pause: true multi_step: 100')
        self.assertTrue(spin_until(lambda: len(clouds) >= 1, 10), 'No first frame after reset')
        spin_until(lambda: False, 0.35)
        self.assertEqual(len(clouds), 1, 'Scanning continued while simulation was paused')
        control_world(partition, 'pause: true multi_step: 4000')
        self.assertTrue(spin_until(lambda: len(clouds) >= 41 and last_clock >= 4_100_000_000, 60),
                        'Timed out collecting the complete scan cycle after reset')
        stamps = [Time.from_msg(msg.header.stamp).nanoseconds for msg in clouds]
        np.testing.assert_array_equal(stamps, np.arange(1, 42) * 100_000_000)

        max_error = 0.0
        coverage = {'ground': [], 'wall': []}
        for i, msg in enumerate(clouds):
            self.assertEqual((msg.header.frame_id, msg.height, msg.width), ('mid360_link', 1, 20000))
            self.assertFalse(msg.is_dense)
            self.assertEqual(msg.point_step, 16)
            self.assertEqual(
                [(field.name, field.offset, field.datatype, field.count) for field in msg.fields],
                [('x', 0, PointField.FLOAT32, 1),
                 ('y', 4, PointField.FLOAT32, 1),
                 ('z', 8, PointField.FLOAT32, 1),
                 ('intensity', 12, PointField.FLOAT32, 1)])
            point_data = read_points_numpy(
                msg, field_names=['x', 'y', 'z', 'intensity']).reshape(20000, 4)
            xyz = point_data[:, :3]
            intensity = point_data[:, 3]
            valid = np.isfinite(xyz).all(axis=1)
            self.assertGreater(valid.sum(), 100)
            self.assertGreater((~valid).sum(), 0)
            self.assertTrue(np.isnan(xyz[~valid]).all(), 'A missing return must have three NaNs')
            np.testing.assert_array_equal(np.unique(intensity), [0.0, 1.0])
            np.testing.assert_array_equal(intensity[valid], np.ones(valid.sum(), dtype=np.float32))
            np.testing.assert_array_equal(intensity[~valid], np.zeros((~valid).sum(), dtype=np.float32))
            points = xyz[valid].astype(float)
            ranges = np.linalg.norm(points, axis=1)
            self.assertTrue(((ranges >= 0.1 - 1e-6) & (ranges <= 40.0 + 1e-6)).all())
            unit = points / ranges[:, None]
            expected = directions[i % 40, valid]
            errors = np.rad2deg(np.arctan2(np.linalg.norm(np.cross(unit, expected), axis=1),
                                           np.einsum('ij,ij->i', unit, expected)))
            max_error = max(max_error, errors.max())
            self.assertLess(errors.max(), 0.05, f'Incorrect direction in frame {i + 1}')
            if i < 5:
                x, y, z = transform_points(points, stand).T
                coverage['ground'].append(angular_cells(points[(abs(z) < 0.015) &
                                                               (abs(x) < 11) & (abs(y) < 11)]))
                coverage['wall'].append(angular_cells(points[(abs(x - 3.0) < 0.025) &
                                                             (abs(y) < 1.4) & (z > 0.05)]))
            if i == 0:
                first = xyz.copy()
                geometry = self.check_scene(orientation, first, directions[0], stand, origin)
            if i == 40:
                np.testing.assert_allclose(xyz, first, atol=1e-4, equal_nan=True)

        occupied = {}
        for surface, frames in coverage.items():
            single, accumulated = len(frames[0]), len(set.union(*frames))
            self.assertGreater(accumulated, 1.4 * single, f'No coverage growth on {surface}')
            occupied[surface] = (single, accumulated)
        print(f'{orientation}: 41 frames at 0.100 s, max direction error {max_error:.7f} deg, '
              f'first frame {geometry}, occupied 0.5-degree cells (one, five) {occupied}', flush=True)

    def check_scene(self, orientation, xyz, directions, stand, origin):
        world = transform_points(xyz.astype(float), stand)
        x, y, z = world.T
        wall = (abs(x - 3) < 0.025) & (abs(y) < 1.4)
        ground = abs(z) < 0.015
        if orientation == 'down':
            wall &= (z > 0.05) & (z < 0.5)
            radius = np.hypot(x, y)
            nearby = ground & (radius >= 0.35) & (radius < 2)
            for sector in [x > abs(y), -x > abs(y), y > abs(x), -y > abs(x)]:
                self.assertGreater(np.count_nonzero(nearby & sector), 50)
            radial_bins = np.unique(np.floor(radius[nearby] * 100)).size
            self.assertGreater(radial_bins, 145, 'Nearby ground is concentrated on fixed rings')
        else:
            wall &= (z > 0.6) & (z < 2.4)
            high = (abs(y - 2) < 0.025) & (abs(x) < 0.45) & (z > 1.1) & (z < 1.8)
            self.assertGreater(high.sum(), 10)
            self.assertGreater((ground & (x < -4)).sum(), 10)
            radial_bins = None
        self.assertGreater(wall.sum(), 40)

        # Predict which CSV slots must hit the interior of the low target's front face.
        # A floor return behind that target or a NaN in one of these slots fails the test.
        rays = transform_points(directions, stand) - origin
        forward, projected = project_onto_plane(origin, rays, axis=1, coordinate=-2.0)
        shadow = (forward & (abs(projected[:, 0]) < 0.4) &
                  (projected[:, 2] > 0.08) & (projected[:, 2] < 0.42))
        self.assertGreater(shadow.sum(), 10)
        np.testing.assert_allclose(y[shadow], -2.0, atol=0.025)

        # Check directions on both sides of the wall edge against their own CSV slots.
        forward, projected = project_onto_plane(origin, rays, axis=0, coordinate=3.0)
        height = forward & (projected[:, 2] > 0.09) & (projected[:, 2] < 2.35)
        side = abs(projected[:, 1])
        inside = height & (side > 1.30) & (side < 1.42)
        outside = height & (side > 1.62) & (side < 1.74)
        self.assertGreater(inside.sum(), 10)
        self.assertGreater(outside.sum(), 10)
        np.testing.assert_allclose(x[inside], 3.0, atol=0.025)
        self.assertFalse(np.any(np.abs(x[outside] - 3.0) < 0.05))
        if orientation == 'down':
            forward, projected = project_onto_plane(origin, rays, axis=0, coordinate=-0.455)
            post = (forward & (projected[:, 1] > 0.028) & (projected[:, 1] < 0.058) &
                    (projected[:, 2] > 0.12) & (projected[:, 2] < 0.42))
            self.assertGreater(post.sum(), 10)
            np.testing.assert_allclose(x[post], -0.455, atol=0.015)
        return dict(hits=int(np.isfinite(x).sum()), origin_z=round(float(origin[2]), 3),
                    wall_x=round(float(np.median(x[wall])), 3),
                    ground_z=round(float(np.median(z[ground])), 4),
                    low_target_occlusions=int(shadow.sum()), near_ground_cm_bins=radial_bins)
