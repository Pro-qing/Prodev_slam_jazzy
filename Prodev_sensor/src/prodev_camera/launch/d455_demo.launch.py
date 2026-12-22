# SPDX-License-Identifier: GPL-3.0-only
from math import isfinite
from pathlib import Path
from tempfile import TemporaryDirectory
from xml.etree import ElementTree

from ament_index_python.packages import get_package_share_path
from launch import LaunchDescription
from launch.actions import (
    DeclareLaunchArgument, ExecuteProcess, IncludeLaunchDescription, OpaqueFunction,
    RegisterEventHandler, Shutdown,
)
from launch.conditions import IfCondition
from launch.event_handlers import OnShutdown
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node
import xacro


def launch_demo(context):
    """Create and start a stand-alone D455 scene.
    生成并启动独立 D455 台架场景。
    """
    share = get_package_share_path('prodev_camera')
    image_noise = float(LaunchConfiguration('image_noise_stddev').perform(context))
    depth_noise = float(LaunchConfiguration('depth_noise_stddev').perform(context))
    for name, value in (('image_noise_stddev', image_noise),
                        ('depth_noise_stddev', depth_noise)):
        if not isfinite(value) or value < 0:
            raise ValueError(f'{name} must be a finite non-negative value')

    description = xacro.process_file(
        str(share / 'urdf' / 'd455_stand.urdf.xacro'),
        mappings={'image_noise_stddev': str(image_noise),
                  'depth_noise_stddev': str(depth_noise)},
    ).toxml()
    gui = IfCondition(LaunchConfiguration('gui'))
    colorize_depth = IfCondition(LaunchConfiguration('colorize_depth'))
    gz_command = ['gz', 'sim', '-r']
    if not gui.evaluate(context):
        gz_command.append('-s')

    generated = TemporaryDirectory(prefix='d455_demo_')
    directory = Path(generated.name)
    stand_file = directory / 'stand.urdf'
    stand_file.write_text(description, encoding='utf-8')
    world = ElementTree.parse(share / 'worlds' / 'd455_test.sdf')
    include = ElementTree.SubElement(world.find('world'), 'include')
    ElementTree.SubElement(include, 'uri').text = stand_file.as_uri()
    world_file = directory / 'd455_test.sdf'
    world.write(world_file, encoding='utf-8', xml_declaration=True)
    gz_command.append(str(world_file))

    return [
        RegisterEventHandler(OnShutdown(on_shutdown=[
            OpaqueFunction(function=lambda _: generated.cleanup())])),
        ExecuteProcess(cmd=gz_command, output='screen', on_exit=Shutdown(reason='Gazebo exited')),
        Node(package='robot_state_publisher', executable='robot_state_publisher',
             parameters=[{'robot_description': description, 'use_sim_time': True}]),
        IncludeLaunchDescription(PythonLaunchDescriptionSource(
            str(share / 'launch' / 'd455_bridge.launch.py'))),
        IncludeLaunchDescription(
            PythonLaunchDescriptionSource(
                str(share / 'launch' / 'd455_depth_colorizer.launch.py')),
            condition=colorize_depth,
            launch_arguments={
                'depth_color_near': LaunchConfiguration('depth_color_near'),
                'depth_color_far': LaunchConfiguration('depth_color_far'),
            }.items(),
        ),
        Node(package='ros_gz_bridge', executable='parameter_bridge', name='d455_clock_bridge',
             arguments=['/clock@rosgraph_msgs/msg/Clock[gz.msgs.Clock']),
        Node(package='rviz2', executable='rviz2', condition=gui,
             arguments=['-d', str(share / 'rviz' / 'd455.rviz')],
             parameters=[{'use_sim_time': True}]),
    ]


def generate_launch_description():
    """Declare demo controls and launch the stand.
    声明演示参数并启动台架。
    """
    return LaunchDescription([
        DeclareLaunchArgument('gui', default_value='true', choices=['true', 'false'],
                              description='Show Gazebo and RViz windows.'),
        DeclareLaunchArgument('colorize_depth', default_value='true', choices=['true', 'false'],
                              description='Publish an RGB depth visualization topic.'),
        DeclareLaunchArgument('depth_color_near', default_value='0.4',
                              description='Near end of the RGB depth range in metres.'),
        DeclareLaunchArgument('depth_color_far', default_value='10.0',
                              description='Far end of the RGB depth range in metres.'),
        DeclareLaunchArgument('image_noise_stddev', default_value='0.005',
                              description='Normalized Gaussian image noise for RGB and IR.'),
        DeclareLaunchArgument('depth_noise_stddev', default_value='0.01',
                              description='Provisional Gaussian depth noise in metres.'),
        OpaqueFunction(function=launch_demo),
    ])
