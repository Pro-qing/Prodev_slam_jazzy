# Copyright 2026 Prodev Maintainer
#
# This program is free software: you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation, either version 3 of the License, or
# (at your option) any later version.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with this program. If not, see <https://www.gnu.org/licenses/>.
from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node
from launch_ros.parameter_descriptions import ParameterValue


def generate_launch_description():
    teleop_console_node = Node(
        package='prodev_control_ui',
        executable='teleop_ui',
        name='teleop_ui',
        output='screen',
        parameters=[{
            'enable_jump': ParameterValue(LaunchConfiguration('enable_jump'), value_type=bool),
        }],
    )

    return LaunchDescription([
        DeclareLaunchArgument(
            'enable_jump', default_value='true',
            description='Enable the one-shot jump request button and J key',
        ),
        teleop_console_node,
    ])
