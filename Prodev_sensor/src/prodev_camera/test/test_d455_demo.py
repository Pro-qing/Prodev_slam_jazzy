# SPDX-License-Identifier: GPL-3.0-only
import importlib.util
import math
import os
import time
import unittest
import xml.etree.ElementTree as ET
from pathlib import Path

from ament_index_python.packages import get_package_prefix, get_package_share_path
from launch import LaunchDescription
from launch.actions import IncludeLaunchDescription, SetEnvironmentVariable
from launch.launch_description_sources import PythonLaunchDescriptionSource
import launch_testing.actions
import numpy as np
import rclpy
from rclpy.qos import qos_profile_sensor_data
from sensor_msgs.msg import CameraInfo, Image
from tf2_ros import Buffer, TransformListener


def generate_test_description():
    """Launch the headless stand with an isolated Gazebo transport partition.
    在独立 Gazebo 分区中启动无窗口台架。
    """
    demo = get_package_share_path('prodev_camera') / 'launch' / 'd455_demo.launch.py'
    partition = f'd455_test_{os.getpid()}'
    return LaunchDescription([
        SetEnvironmentVariable('GZ_PARTITION', partition),
        IncludeLaunchDescription(PythonLaunchDescriptionSource(str(demo)),
                                 launch_arguments={'gui': 'false'}.items()),
        launch_testing.actions.ReadyToTest(),
    ]), {'partition': partition}


class TestD455Demo(unittest.TestCase):
    """Check published profiles, optical TF, and geometry-derived depth.
    检查输出规格、光学 TF 和由场景几何生成的深度。
    """

    def test_streams_and_known_wall_depth(self):
        rclpy.init()
        self.addCleanup(rclpy.shutdown)
        node = rclpy.create_node('d455_test_observer')
        self.addCleanup(node.destroy_node)
        tf_buffer = Buffer()
        listener = TransformListener(tf_buffer, node)
        self.addCleanup(listener.unregister)

        profiles = {
            'color': ('image_raw', 1280, 800, 'rgb8', 'd455_color_optical_frame',
                      640.0, 627.874230847),
            'infra1': ('image_rect_raw', 1280, 720, 'mono8', 'd455_infra1_optical_frame',
                       674.419280180, 649.457191898),
            'infra2': ('image_rect_raw', 1280, 720, 'mono8', 'd455_infra2_optical_frame',
                       674.419280180, 649.457191898),
            'depth': ('image_rect_raw', 1280, 720, '32FC1', 'd455_depth_optical_frame',
                      674.419280180, 649.457191898),
        }
        images = {}
        colorized = {}
        mono = {}
        raw_depths = {}
        camera_info = {}

        def stamp_key(message):
            return (message.header.stamp.sec, message.header.stamp.nanosec)

        def collect_profile(message, stream):
            images.setdefault(stream, message)
            if stream == 'depth':
                raw_depths[stamp_key(message)] = message

        for stream in profiles:
            suffix = profiles[stream][0]
            node.create_subscription(
                Image, f'/d455/{stream}/{suffix}',
                lambda msg, key=stream: collect_profile(msg, key), qos_profile_sensor_data)
            node.create_subscription(
                CameraInfo, f'/d455/{stream}/camera_info',
                lambda msg, key=stream: camera_info.setdefault(key, msg), qos_profile_sensor_data)
        node.create_subscription(
            Image, '/d455/depth/image_color',
            lambda msg: colorized.__setitem__(stamp_key(msg), msg), qos_profile_sensor_data)
        node.create_subscription(
            Image, '/d455/depth/image_mono',
            lambda msg: mono.__setitem__(stamp_key(msg), msg), qos_profile_sensor_data)

        def ready():
            return (len(images) == len(profiles)
                    and len(camera_info) == len(profiles)
                    and bool(set(raw_depths) & set(colorized) & set(mono)))

        deadline = time.monotonic() + 90
        while not ready() and time.monotonic() < deadline:
            rclpy.spin_once(node, timeout_sec=0.1)
        self.assertTrue(ready(), 'Timed out waiting for all image and CameraInfo streams')

        for stream, (suffix, width, height, encoding, frame_id, expected_fx, expected_fy) in profiles.items():
            image = images[stream]
            info = camera_info[stream]
            self.assertEqual((image.width, image.height, image.encoding),
                             (width, height, encoding), stream)
            self.assertEqual((image.header.frame_id, info.header.frame_id),
                             (frame_id, frame_id), stream)
            self.assertEqual((info.width, info.height), (width, height), stream)
            self.assertAlmostEqual(info.k[0], expected_fx, delta=0.1, msg=f'{stream} fx')
            self.assertAlmostEqual(info.k[4], expected_fy, delta=0.1, msg=f'{stream} fy')
            self.assertAlmostEqual(info.k[2], width / 2.0, delta=1.0, msg=stream)
            self.assertAlmostEqual(info.k[5], height / 2.0, delta=1.0, msg=stream)

        depth = images['depth']
        dtype = np.dtype('>f4' if depth.is_bigendian else '<f4')
        depth_values = np.frombuffer(depth.data, dtype=dtype).reshape(depth.height, depth.width)
        center = depth_values[356:364, 636:644]
        center = center[np.isfinite(center) & (center > 0.4)]
        self.assertGreater(center.size, 32, 'Known wall was not rendered in the center depth ROI')
        self.assertAlmostEqual(float(np.median(center)), 2.9055, delta=0.08,
                               msg='Depth should come from the wall at x=3.0 m')
        self.assertGreater(float(np.std(center)), 0.003,
                           'Configured Gaussian depth noise was not present in the wall ROI')

        common_stamps = set(raw_depths) & set(colorized) & set(mono)
        output_stamp = next(iter(common_stamps))
        depth = raw_depths[output_stamp]
        color_image = colorized[output_stamp]
        mono_image = mono[output_stamp]
        output_depth_values = np.frombuffer(depth.data, dtype=dtype).reshape(
            depth.height, depth.width)
        self.assertEqual((color_image.width, color_image.height, color_image.encoding),
                         (1280, 720, 'rgb8'))
        self.assertEqual(color_image.header.frame_id, 'd455_depth_optical_frame')
        self.assertEqual(color_image.step, color_image.width * 3)
        self.assertEqual((mono_image.width, mono_image.height, mono_image.encoding),
                         (1280, 720, 'mono8'))
        self.assertEqual(mono_image.header.frame_id, 'd455_depth_optical_frame')
        self.assertEqual(mono_image.step, mono_image.width)
        self.assertEqual(stamp_key(depth), stamp_key(color_image))
        self.assertEqual(stamp_key(depth), stamp_key(mono_image))

        valid = (np.isfinite(output_depth_values)
                 & (output_depth_values >= 0.4) & (output_depth_values <= 10.0))
        gray = np.frombuffer(mono_image.data, dtype=np.uint8).reshape(
            mono_image.height, mono_image.width)
        self.assertTrue(np.all(gray[valid] > 0), 'Valid depth samples must remain visible')
        self.assertGreater(np.unique(gray[valid]).size, 1,
                           'Grayscale depth should vary across valid scene depths')
        colors = np.frombuffer(color_image.data, dtype=np.uint8).reshape(
            color_image.height, color_image.width, 3)
        self.assertGreater(np.unique(colors[valid], axis=0).shape[0], 1,
                           'Colorized depth should vary across valid scene depths')
        self.assertGreater(
            int(np.count_nonzero(colors[356:364, 636:644])), 0,
            'Colorized depth should show the known wall')

        depth_colorizer = (Path(get_package_prefix('prodev_camera')) / 'lib' / 'prodev_camera'
                           / 'depth_colorizer.py')
        spec = importlib.util.spec_from_file_location('d455_depth_colorizer_test', depth_colorizer)
        converter = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(converter)
        sample_depths = np.array([[0.4, 5.2, 10.0, np.nan, 0.3, 10.1, np.inf]],
                                 dtype=np.float32)
        sample_gray, sample_colors = converter.depth_to_visuals(sample_depths, 0.4, 10.0)
        self.assertGreater(np.unique(sample_gray[0, :3]).size, 1)
        self.assertTrue(np.all(sample_gray[0, :3] > 0))
        self.assertTrue(np.all(sample_gray[0, 3:] == 0),
                        'Invalid and out-of-range grayscale pixels must be black')
        self.assertTrue(np.all(sample_colors[0, 3:] == 0),
                        'Invalid and out-of-range color pixels must be black')

        xacro_path = get_package_share_path('prodev_camera') / 'urdf' / 'd455.xacro'
        xacro_root = ET.parse(xacro_path).getroot()
        housing = next(visual for visual in xacro_root.findall('.//visual')
                       if visual.attrib.get('name') == 'housing')
        housing_rpy = tuple(float(value) for value in housing.find('origin').attrib['rpy'].split())
        self.assertAlmostEqual(housing_rpy[0], 0.0, delta=1e-9)
        self.assertAlmostEqual(housing_rpy[1], math.pi / 2.0, delta=1e-9)
        self.assertAlmostEqual(housing_rpy[2], 0.0, delta=1e-9)

        rviz_path = get_package_share_path('prodev_camera') / 'rviz' / 'd455.rviz'
        rviz_lines = rviz_path.read_text(encoding='utf-8').splitlines()

        def rviz_image_topic(display_name):
            display_index = next(
                index for index, line in enumerate(rviz_lines)
                if line.strip() == f'Name: {display_name}')
            return next(
                line.split('Value:', 1)[1].strip()
                for line in rviz_lines[display_index:display_index + 8]
                if 'Value:' in line)

        self.assertEqual(rviz_image_topic('Depth'), '/d455/depth/image_mono')
        self.assertEqual(rviz_image_topic('Depth colorized'), '/d455/depth/image_color')

        mesh = get_package_share_path('prodev_camera') / 'meshes' / 'd455_external.stl'
        self.assertTrue(mesh.is_file(), 'D455 external mesh was not installed')

        deadline = time.monotonic() + 15
        while (not tf_buffer.can_transform('d455_infra1_optical_frame',
                                           'd455_infra2_optical_frame', rclpy.time.Time())
               and time.monotonic() < deadline):
            rclpy.spin_once(node, timeout_sec=0.1)
        self.assertTrue(tf_buffer.can_transform('d455_infra1_optical_frame',
                                                'd455_infra2_optical_frame', rclpy.time.Time()))
        baseline = tf_buffer.lookup_transform('d455_infra1_optical_frame',
                                              'd455_infra2_optical_frame', rclpy.time.Time())
        self.assertAlmostEqual(baseline.transform.translation.x, 0.095, delta=1e-6)
        self.assertAlmostEqual(baseline.transform.translation.y, 0.0, delta=1e-6)
        self.assertAlmostEqual(baseline.transform.translation.z, 0.0, delta=1e-6)

        expected_sensor_positions = {
            'color': 0.0,
            'infra1': 0.0475,
            'infra2': -0.0475,
            'depth': 0.0475,
        }
        expected_optical_rotation = (-0.5, 0.5, -0.5, 0.5)
        for stream, y_position in expected_sensor_positions.items():
            sensor_tf = tf_buffer.lookup_transform(
                'd455_link', f'd455_{stream}_optical_frame', rclpy.time.Time())
            translation = sensor_tf.transform.translation
            rotation = sensor_tf.transform.rotation
            self.assertAlmostEqual(translation.x, 0.0145, delta=1e-6, msg=stream)
            self.assertAlmostEqual(translation.y, y_position, delta=1e-6, msg=stream)
            self.assertAlmostEqual(translation.z, 0.0, delta=1e-6, msg=stream)
            for actual, expected in zip(
                    (rotation.x, rotation.y, rotation.z, rotation.w), expected_optical_rotation):
                self.assertAlmostEqual(actual, expected, delta=1e-6, msg=f'{stream} optical TF')


if __name__ == '__main__':
    unittest.main()
