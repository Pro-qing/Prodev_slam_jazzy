from launch import LaunchDescription
from launch_ros.actions import Node

def generate_launch_description():
    teleop_console_node = Node(
        package='prodev_control_ui',
        executable='teleop_ui',
        name='teleop_ui',
        output='screen',
    )

    return LaunchDescription([
        teleop_console_node,
    ])