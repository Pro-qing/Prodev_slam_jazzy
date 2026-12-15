from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, OpaqueFunction
from launch.conditions import IfCondition
from launch.substitutions import LaunchConfiguration, PathJoinSubstitution
from launch_ros.actions import Node
from launch_ros.parameter_descriptions import ParameterValue
from launch_ros.substitutions import FindPackageShare

from prodev_model.initial_pose import joint_state_zeros, load_model


def _create_preview(context):
    params, description = load_model(
        LaunchConfiguration('xacro_file').perform(context),
        LaunchConfiguration('params_file').perform(context),
        LaunchConfiguration('limits_file').perform(context),
    )
    use_gui = IfCondition(LaunchConfiguration('use_gui')).evaluate(context)
    publisher = 'joint_state_publisher_gui' if use_gui else 'joint_state_publisher'
    return [
        Node(
            package='robot_state_publisher',
            executable='robot_state_publisher',
            output='screen',
            parameters=[{'robot_description': ParameterValue(description, value_type=str)}],
        ),
        Node(
            package=publisher,
            executable=publisher,
            output='screen',
            parameters=[{'zeros': joint_state_zeros(params)}],
        ),
        Node(
            package='rviz2',
            executable='rviz2',
            name='rviz2',
            output='screen',
            arguments=['-d', LaunchConfiguration('rviz_config')],
        ),
    ]


def generate_launch_description():
    pkg_share = FindPackageShare('prodev_model')
    return LaunchDescription([
        DeclareLaunchArgument(
            'use_gui', default_value='true',
            description='Show joint sliders. Without sliders the configured pose is held.',
        ),
        DeclareLaunchArgument(
            'xacro_file',
            default_value=PathJoinSubstitution([pkg_share, 'urdf', 'wheel_leg.urdf.xacro']),
            description='Path to the Xacro file to be processed',
        ),
        DeclareLaunchArgument(
            'params_file',
            default_value=PathJoinSubstitution([pkg_share, 'config', 'physical_params.yaml']),
            description='Path to the physical parameters YAML file',
        ),
        DeclareLaunchArgument(
            'limits_file',
            default_value=PathJoinSubstitution([pkg_share, 'config', 'joint_limits.yaml']),
            description='Path to the joint limits YAML file',
        ),
        DeclareLaunchArgument(
            'rviz_config',
            default_value=PathJoinSubstitution([pkg_share, 'rviz', 'demo.rviz']),
            description='Path to the RViz2 configuration file',
        ),
        OpaqueFunction(function=_create_preview),
    ])
