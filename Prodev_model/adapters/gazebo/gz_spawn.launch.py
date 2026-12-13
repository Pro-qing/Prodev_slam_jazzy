from launch import LaunchDescription
from launch.actions import IncludeLaunchDescription
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch.substitutions import Command, FindExecutable, PathJoinSubstitution
from launch_ros.actions import Node
from launch_ros.substitutions import FindPackageShare


def generate_launch_description():
    pkg_share = FindPackageShare("prodev_model")
    ros_gz_sim_share = FindPackageShare("ros_gz_sim")

    xacro_file = PathJoinSubstitution([pkg_share, "adapters","gazebo", "wheel_leg_gazebo.xacro"])
    params_file = PathJoinSubstitution([pkg_share, "config", "physical_params.yaml"])
    limits_file = PathJoinSubstitution([pkg_share, "config", "joint_limits.yaml"])

    robot_description = {
        "robot_description": Command(
            [
                FindExecutable(name="xacro"),
                " ",
                xacro_file,
                " params_file:=",
                params_file,
                " limits_file:=",
                limits_file,
            ]
        )
    }

    rsp_node = Node(
        package="robot_state_publisher",
        executable="robot_state_publisher",
        output="screen",
        parameters=[robot_description],
    )

    gz_sim = IncludeLaunchDescription(
        PythonLaunchDescriptionSource(
            PathJoinSubstitution([ros_gz_sim_share, "launch", "gz_sim.launch.py"])
        ),
        launch_arguments={"gz_args": "-r empty.sdf"}.items(),
    )

    spawn_robot = Node(
        package="ros_gz_sim",
        executable="create",
        output="screen",
        arguments=[
            "-topic",
            "robot_description",
            "-name",
            "wheel_leg_robot",
            "-z",
            "0.45",
        ],
    )

    return LaunchDescription([rsp_node, gz_sim, spawn_robot])