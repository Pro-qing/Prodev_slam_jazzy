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
    share = get_package_share_path('prodev_sensor')
    max_range = float(LaunchConfiguration('max_range').perform(context))
    if not isfinite(max_range) or max_range <= 0.1:
        raise ValueError('max_range must be a finite distance greater than 0.1 m')
    description = xacro.process_file(
        str(share / 'urdf' / 'mid360_stand.urdf.xacro'),
        mappings={'max_range': str(max_range),
                  'mount_orientation': LaunchConfiguration('mount_orientation').perform(context)},
    ).toxml()
    gui = IfCondition(LaunchConfiguration('gui'))
    gz_command = ['gz', 'sim', '-r']
    if not gui.evaluate(context):
        gz_command.append('-s')
    # A world reset restores initial entities. Include the same URDF used for TF at load time.
    generated = TemporaryDirectory(prefix='mid360_demo_')
    directory = Path(generated.name)
    stand_file = directory / 'stand.urdf'
    stand_file.write_text(description, encoding='utf-8')
    world = ElementTree.parse(share / 'worlds' / 'mid360_test.sdf')
    include = ElementTree.SubElement(world.find('world'), 'include')
    ElementTree.SubElement(include, 'uri').text = stand_file.as_uri()
    world_file = directory / 'mid360_test.sdf'
    world.write(world_file, encoding='utf-8', xml_declaration=True)
    gz_command.append(str(world_file))

    return [
        RegisterEventHandler(OnShutdown(on_shutdown=[
            OpaqueFunction(function=lambda _: generated.cleanup())])),
        ExecuteProcess(cmd=gz_command, output='screen', on_exit=Shutdown(reason='Gazebo exited')),
        Node(package='robot_state_publisher', executable='robot_state_publisher',
             parameters=[{'robot_description': description, 'use_sim_time': True}]),
        IncludeLaunchDescription(PythonLaunchDescriptionSource(
            str(share / 'launch' / 'mid360_bridge.launch.py'))),
        Node(package='ros_gz_bridge', executable='parameter_bridge', name='mid360_clock_bridge',
             arguments=['/clock@rosgraph_msgs/msg/Clock[gz.msgs.Clock']),
        Node(package='rviz2', executable='rviz2', condition=gui,
             arguments=['-d', str(share / 'rviz' / 'mid360.rviz')],
             parameters=[{'use_sim_time': True}]),
    ]


def generate_launch_description():
    return LaunchDescription([
        DeclareLaunchArgument('gui', default_value='true', choices=['true', 'false'],
                              description='Show the Gazebo and RViz windows.'),
        DeclareLaunchArgument('mount_orientation', default_value='down', choices=['down', 'up'],
                              description='Direction of the lidar +Z axis in the stand frame.'),
        DeclareLaunchArgument('max_range', default_value='40.0',
                              description='Maximum simulated lidar range in metres.'),
        OpaqueFunction(function=launch_demo),
    ])
