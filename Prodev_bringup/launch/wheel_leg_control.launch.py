# Copyright 2026 Prodev Maintainer
#
# Permission is hereby granted, free of charge, to any person obtaining a copy
# of this software and associated documentation files (the "Software"), to deal
# in the Software without restriction, including without limitation the rights
# to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
# copies of the Software, and to permit persons to whom the Software is
# furnished to do so, subject to the following conditions:
#
# The above copyright notice and this permission notice shall be included in
# all copies or substantial portions of the Software.
#
# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL
# THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
# LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
# OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
# THE SOFTWARE.
from launch import LaunchDescription
from launch.actions import (
    DeclareLaunchArgument,
    ExecuteProcess,
    IncludeLaunchDescription,
    TimerAction,
)
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch.substitutions import LaunchConfiguration, PathJoinSubstitution
from launch_ros.substitutions import FindPackageShare


def generate_launch_description():
    control_launch = PathJoinSubstitution([
        FindPackageShare('prodev_control'), 'launch', 'balance_empty.launch.py',
    ])
    ui_launch = PathJoinSubstitution([
        FindPackageShare('prodev_control_ui'), 'launch', 'teleop_console.launch.py',
    ])
    default_params = PathJoinSubstitution([
        FindPackageShare('prodev_control'), 'config', 'balance.yaml',
    ])

    start_control = IncludeLaunchDescription(
        PythonLaunchDescriptionSource(control_launch),
        launch_arguments={
            'balance_params': LaunchConfiguration('balance_params'),
        }.items(),
    )
    open_gazebo_gui = TimerAction(
        period=3.0,
        actions=[ExecuteProcess(
            cmd=['gz', 'sim', '-g'],
            output='screen',
            name='gazebo_gui',
        )],
    )
    start_teleop = IncludeLaunchDescription(
        PythonLaunchDescriptionSource(ui_launch),
        launch_arguments={'enable_jump': 'false'}.items(),
    )

    return LaunchDescription([
        DeclareLaunchArgument(
            'balance_params',
            default_value=default_params,
            description='Balance controller parameter YAML file',
        ),
        start_control,
        open_gazebo_gui,
        start_teleop,
    ])
