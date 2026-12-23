# SPDX-License-Identifier: GPL-3.0-only
from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch_ros.actions import Node
from launch.substitutions import LaunchConfiguration


def generate_launch_description():
    return LaunchDescription([
        DeclareLaunchArgument(
            'input_topic', default_value='/d455/depth/image_rect_raw',
            description='Metric 32FC1 depth input topic.'),
        DeclareLaunchArgument(
            'output_topic', default_value='/d455/depth/image_color',
            description='RGB visualization output topic.'),
        DeclareLaunchArgument(
            'mono_topic', default_value='/d455/depth/image_mono',
            description='Grayscale visualization output topic.'),
        DeclareLaunchArgument(
            'depth_color_near', default_value='0.4',
            description='Near end of the visualization range in metres.'),
        DeclareLaunchArgument(
            'depth_color_far', default_value='10.0',
            description='Far end of the visualization range in metres.'),
        Node(
            package='prodev_camera',
            executable='depth_colorizer.py',
            name='d455_depth_colorizer',
            output='screen',
            parameters=[{
                'input_topic': LaunchConfiguration('input_topic'),
                'output_topic': LaunchConfiguration('output_topic'),
                'mono_topic': LaunchConfiguration('mono_topic'),
                'near_m': LaunchConfiguration('depth_color_near'),
                'far_m': LaunchConfiguration('depth_color_far'),
                'use_sim_time': True,
            }],
        ),
    ])
