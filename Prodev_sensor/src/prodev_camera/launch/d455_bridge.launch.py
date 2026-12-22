# SPDX-License-Identifier: GPL-3.0-only
from launch import LaunchDescription
from launch_ros.actions import Node


def generate_launch_description():
    """Bridge the four simulated streams and their CameraInfo.
    桥接四路仿真图像及其 CameraInfo。
    """
    streams = (
        ('color', 'd455_color_optical_frame'),
        ('infra1', 'd455_infra1_optical_frame'),
        ('infra2', 'd455_infra2_optical_frame'),
        ('depth', 'd455_depth_optical_frame'),
    )
    bridges = []
    for stream, frame_id in streams:
        bridges.append(Node(
            package='ros_gz_bridge', executable='parameter_bridge',
            name=f'd455_{stream}_bridge', output='screen',
            arguments=[
                f'/d455/{stream}/' + ('image_raw' if stream == 'color' else 'image_rect_raw')
                + f'@sensor_msgs/msg/Image[gz.msgs.Image',
                f'/d455/{stream}/camera_info@sensor_msgs/msg/CameraInfo[gz.msgs.CameraInfo',
            ],
            parameters=[{'override_frame_id': frame_id}],
        ))
    return LaunchDescription(bridges)
