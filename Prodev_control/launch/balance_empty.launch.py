from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, IncludeLaunchDescription, LogInfo
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch.substitutions import LaunchConfiguration, PathJoinSubstitution
from launch_ros.actions import Node
from launch_ros.substitutions import FindPackageShare


def generate_launch_description():
    model_launch = PathJoinSubstitution([
        FindPackageShare('prodev_model'),
        'adapters',
        'gazebo',
        'gz_spawn.launch.py',
    ])
    default_params = PathJoinSubstitution([
        FindPackageShare('prodev_control'), 'config', 'balance.yaml',
    ])
    empty_world = PathJoinSubstitution([
        FindPackageShare('prodev_control'), 'worlds', 'empty_with_imu.sdf',
    ])

    return LaunchDescription([
        DeclareLaunchArgument(
            'balance_params',
            default_value=default_params,
            description='Balance controller parameter YAML file',
        ),
        LogInfo(msg='Starting Gazebo Sim in server-only mode without a GUI.'),
        IncludeLaunchDescription(
            PythonLaunchDescriptionSource(model_launch),
            launch_arguments={
                'pose_test_rail': 'false',
                'gz_args': ['-s ', empty_world],
            }.items(),
        ),
        Node(
            package='ros_gz_bridge',
            executable='parameter_bridge',
            name='world_control_bridge',
            arguments=[
                '/world/empty/control@ros_gz_interfaces/srv/ControlWorld',
            ],
            output='screen',
        ),
        Node(
            package='prodev_control',
            executable='balance_controller_node',
            name='balance_controller',
            parameters=[LaunchConfiguration('balance_params')],
            output='screen',
        ),
    ])
