# SPDX-License-Identifier: GPL-3.0-only
from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node


def generate_launch_description():
    name = LaunchConfiguration('name')
    return LaunchDescription([
        DeclareLaunchArgument('name', default_value='mid360',
                              description='Instance name passed to the livox_mid360 macro.'),
        Node(
            package='ros_gz_bridge', executable='parameter_bridge',
            name=[name, '_points_bridge'], output='screen',
            arguments=[
                ['/', name, '/points@sensor_msgs/msg/PointCloud2[gz.msgs.PointCloudPacked'],
            ],
        ),
    ])
