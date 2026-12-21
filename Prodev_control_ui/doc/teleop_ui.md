# Prodev Wheel-Leg Teleoperation UI

> **English | [简体中文](teleop_ui_CN.md) | [Project README](../../README.md)**

The Qt teleoperation UI accepts driving, lifting, and jump requests for the wheel-leg robot, and displays odometry published by the control node. The integrated launch connects wheel-leg balancing, driving, lift-after-stop behavior, and body-height feedback. Jump control is not implemented, so the integrated launch disables the jump button.

![Prototype of the wheel-leg robot teleoperation UI](ui/teleop-console.svg)

[Open the editable SVG prototype](ui/teleop-console.svg)

## Inputs and Displays

| Input | Behavior |
| --- | --- |
| `W` / `S` | Request forward / reverse linear velocity |
| `A` / `D` | Request left / right yaw rate. These can be combined with linear velocity |
| `Q` / `E` | Request a higher / lower target body height after the robot stops and its wheels settle |
| Space or the central stop button | Send drive-stop and lift-stop commands |
| `J` or the jump button | Publish one jump request. Jump control is not implemented |
| Speed sliders and direction keys | Adjust the target magnitudes of linear and angular velocity |

The default linear speed magnitude is `0.20 m/s`, with a range of `0–0.50 m/s`. The default angular speed magnitude is `0.60 rad/s`, with a range of `0–1.50 rad/s`. Releasing a key, losing window focus, or closing the window clears the input and sends zero values.

The window displays signed linear velocity, angular velocity, and body height from `/odom`. It reports a feedback timeout if no new message arrives for more than 1 second.

## ROS 2 Interfaces

| Direction | Interface | Purpose |
| --- | --- | --- |
| UI to controller | `/cmd_vel` · `geometry_msgs/msg/Twist` | `linear.x` and `angular.z` are the target linear velocity and yaw rate |
| UI to controller | `/cmd_lift` · `std_msgs/msg/Int8` | `1` raises, `-1` lowers, and `0` stops height adjustment |
| UI to controller | `/cmd_jump` · `std_msgs/msg/Empty` | Request one jump |
| Controller to UI | `/odom` · `nav_msgs/msg/Odometry` | Feedback for linear velocity, angular velocity, and estimated body height |

The integrated entry point is `Prodev_bringup/wheel_leg_control.launch.py`. On a fault or critical feedback timeout, the controller zeros wheel torque and requests a Gazebo pause. Dynamic balance during lifting still needs validation. Residual rolling has been observed after lifting to a high position. The `prodev_control_ui` package implements the UI controls and topic behavior.

## Launch

From the repository root, build and start the development container with GUI support.

~~~bash
bash scripts/docker_run.sh --build --gui --dev
~~~

Launch the wheel-leg simulation, balance controller, and teleoperation UI.

~~~bash
source /opt/ros/jazzy/setup.bash
cd /ros2_ws
colcon build --symlink-install --packages-up-to prodev_control_ui Prodev_bringup
source install/setup.bash
ros2 launch Prodev_bringup wheel_leg_control.launch.py
~~~

## Further Development

The current `main` branch includes balance control, state estimation, wheel-leg odometry, driving, and lift-after-stop behavior. Next, validate repeatability, disturbance recovery, and balance compensation at different heights, then implement jump and landing control. SLAM and Nav2 integration is scheduled after validating the wheel-leg LiDAR, odometry, and TF links. See the [development roadmap](../../docs/ROADMAP.md).
