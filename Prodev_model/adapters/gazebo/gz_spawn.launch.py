from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, IncludeLaunchDescription, LogInfo, OpaqueFunction
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch.substitutions import LaunchConfiguration, PathJoinSubstitution
from launch_ros.actions import Node
from launch_ros.parameter_descriptions import ParameterValue
from launch_ros.substitutions import FindPackageShare

from prodev_model.initial_pose import calculate_spawn_height, load_model

def _after_success(step, *next_actions):
    def handle_exit(event, context):
        if context.is_shutdown:
            return

        if event.returncode != 0:
            raise RuntimeError(
                f'{step} failed with exit code {event.returncode}'
            )

        return list(next_actions)

    return handle_exit

def _create_simulation_nodes(context):
    xacro_file = PathJoinSubstitution([
        FindPackageShare('prodev_model'), 'adapters', 'gazebo', 'wheel_leg_gazebo.xacro',
    ])
    params, description = load_model(
        xacro_file.perform(context),
        LaunchConfiguration('params_file').perform(context),
        LaunchConfiguration('limits_file').perform(context),
        pose_test_rail=LaunchConfiguration('pose_test_rail').perform(context),
    )
    spawn_height = calculate_spawn_height(params)
    controllers_file = PathJoinSubstitution([
        FindPackageShare('prodev_model'),
        'config',
        'controllers.yaml',
    ])
    clock_bridge = Node(
        package='ros_gz_bridge',
        executable='parameter_bridge',
        name='clock_bridge',
        arguments=[
            '/clock@rosgraph_msgs/msg/Clock[gz.msgs.Clock',
        ],
        output='screen',
    )
    imu_bridge = Node(
        package='ros_gz_bridge',
        executable='parameter_bridge',
        name='imu_bridge',
        arguments=[
            '/imu@sensor_msgs/msg/Imu[gz.msgs.IMU',
        ],
        parameters=[{'override_frame_id': 'base_link'}],
        output='screen',
    )
    lidar_bridge = IncludeLaunchDescription(
        PythonLaunchDescriptionSource(PathJoinSubstitution([
            FindPackageShare('prodev_sensor'),
            'launch',
            'mid360_bridge.launch.py',
        ])),
        launch_arguments={'name': 'mid360'}.items(),
    )
    rsp_node = Node(
        package='robot_state_publisher',
        executable='robot_state_publisher',
        output='screen',
        parameters=[{
            'robot_description': ParameterValue(
                description,
                value_type=str
            ),
            'use_sim_time': True,
        }],
    )
    gz_sim = IncludeLaunchDescription(
        PythonLaunchDescriptionSource(PathJoinSubstitution([
            FindPackageShare('ros_gz_sim'), 'launch', 'gz_sim.launch.py',
        ])),
        launch_arguments={'gz_args': LaunchConfiguration('gz_args')}.items(),
    )
    controller_spawner = Node(
        package='controller_manager',
        executable='spawner',
        output='screen',
        arguments=[
            'joint_state_broadcaster',
            'leg_trajectory_controller',
            'wheel_effort_controller',
            '-c', '/controller_manager',
            '--param-file', controllers_file,
            '--activate-as-group',
            '--controller-manager-timeout', '30',
            '--switch-timeout', '30',
            '--service-call-timeout', '35',
        ],
        on_exit=_after_success('Controller activation')
    )
    spawn_robot = Node(
        package='ros_gz_sim',
        executable='create',
        output='screen',
        arguments=[
            '-topic', 'robot_description',
            '-name', 'wheel_leg_robot',
            '-z', f'{spawn_height:.9f}',
        ],
        on_exit=_after_success(
            'Robot spawning',
            controller_spawner,
        ),
    )
    return [
        LogInfo(
            msg=f'Spawning wheel_leg_robot at z = {spawn_height:.6f} m'
        ),
        clock_bridge,
        imu_bridge,
        lidar_bridge,
        rsp_node,
        gz_sim,
        spawn_robot,
    ]


def generate_launch_description():
    pkg_share = FindPackageShare('prodev_model')
    return LaunchDescription([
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
            'pose_test_rail', default_value='false', choices=['true', 'false'],
            description='Keep the body upright on a vertical rail for startup pose tests',
        ),
        DeclareLaunchArgument(
            'gz_args', default_value='-r empty.sdf',
            description='Arguments passed to Gazebo Sim',
        ),
        OpaqueFunction(function=_create_simulation_nodes),
    ])
