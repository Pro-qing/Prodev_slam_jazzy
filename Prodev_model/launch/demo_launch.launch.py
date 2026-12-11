from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.conditions import IfCondition
from launch.substitutions import Command, FindExecutable, LaunchConfiguration, PathJoinSubstitution
from launch_ros.actions import Node
from launch_ros.substitutions import FindPackageShare

def generate_launch_description():
    pkg_share = FindPackageShare(package='prodev_model')

    default_xacro_file = PathJoinSubstitution(
        [pkg_share, 'urdf', 'wheel_leg.urdf.xacro']
    )

    default_params = PathJoinSubstitution(
        [pkg_share, 'config', 'physical_params.yaml']
    )

    default_limits = PathJoinSubstitution(
        [pkg_share, 'config', 'joint_limits.yaml']
    )

    default_rviz = PathJoinSubstitution(
        [pkg_share, "rviz", "demo.rviz"]
    )

    use_gui_arg = DeclareLaunchArgument(
        'use_gui',
        default_value='true',
        description="Whether to launch joint_state_publisher_gui",
    )

    xacro_file_arg = DeclareLaunchArgument(
        'xacro_file',
        default_value=default_xacro_file,
        description='Path to the xacro file to be processed',
    )

    params_file_arg = DeclareLaunchArgument(
        'params_file',
        default_value=default_params,
        description='Path to the physical parameters YAML file',
    )

    limits_file_arg = DeclareLaunchArgument(
        'limits_file',
        default_value=default_limits,
        description='Path to the joint limits YAML file',
    )

    rviz_config_arg = DeclareLaunchArgument(
        "rviz_config",
        default_value=default_rviz,
        description="Path to RViz2 config (.rviz) file",
    )

    robot_description = {
        "robot_description": Command(
            [
                FindExecutable(name="xacro"),
                " ",
                LaunchConfiguration("xacro_file"),
                " params_file:=",
                LaunchConfiguration("params_file"),
                " limits_file:=",
                LaunchConfiguration("limits_file"),
            ]
        )
    }

    robot_state_publisher_node = Node(
        package="robot_state_publisher",
        executable="robot_state_publisher",
        output="screen",
        parameters=[robot_description],
    )

    joint_state_publisher_gui_node = Node(
        package="joint_state_publisher_gui",
        executable="joint_state_publisher_gui",
        output="screen",
        condition=IfCondition(LaunchConfiguration("use_gui")),
    )

    rviz_cmd = ["rviz2"]
    rviz_node = Node(
        package="rviz2",
        executable="rviz2",
        name="rviz2",
        output="screen",
        arguments=["-d", LaunchConfiguration("rviz_config")],
    )

    return LaunchDescription(
        [
            use_gui_arg,
            xacro_file_arg,
            params_file_arg,
            limits_file_arg,
            rviz_config_arg,
            robot_state_publisher_node,
            joint_state_publisher_gui_node,
            rviz_node,
        ]
    )

