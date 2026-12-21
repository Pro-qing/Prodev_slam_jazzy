# Prodev Control

> English | [简体中文](readme_CN.md) | [Project README](../README.md)

`prodev_control` provides pitch balancing, forward speed, and steering control for the wheel-leg model. Its node subscribes to the IMU, joint states, velocity commands, and lift commands. It publishes left and right wheel torques, leg joint trajectories, and odometry. Jump control has not been implemented.

## Run

The recommended setup is the project Docker development container. From `/ros2_ws`, start the complete system with the empty Gazebo world, balance controller, Gazebo GUI, and teleoperation UI. The jump control is disabled.

```bash
source /opt/ros/jazzy/setup.bash
cd /ros2_ws
colcon build --packages-up-to prodev_control_ui Prodev_bringup --symlink-install
source install/setup.bash
ros2 launch Prodev_bringup wheel_leg_control.launch.py
```

Use `W/S` to drive, `A/D` to steer, and `Q/E` to adjust the target body height. Space stops the robot. The speed sliders are limited to `0.50 m/s` and `1.50 rad/s`. Running `ros2 launch prodev_control balance_empty.launch.py` by itself starts a balance simulation without a GUI.

## Control and Safety

- Velocity targets come from `/cmd_vel`. The controller limits them to `±0.50 m/s` and `±1.50 rad/s`. Yaw rate is estimated from differential wheel speed, and steering is produced by differential wheel torque.
- If `/cmd_vel` is not updated for more than 250 ms, the target returns to zero-speed balance.
- `/cmd_lift` values `1`, `-1`, and `0` mean raise, lower, and stop adjusting. Body height changes at `0.02 m/s`, within the target range of `0.468–0.545 m`.
- Lifting starts only when the drive target is zero and the wheels have stopped. The speed PI is paused during lifting, pitch balance remains active, and driving commands are rejected. After Q/E is released, the current height is held. Driving resumes after both legs reach the target pose.
- Linear and angular velocity in `/odom` are estimated from wheel speed. `pose.pose.position.z` is estimated from forward kinematics using both leg joint angles. This estimate assumes symmetric legs and wheel contact with flat ground.
- If feedback times out, the tilt exceeds its limit, or wheel speed exceeds its limit, the controller zeros the torques and requests that Gazebo pause.
- A short empty-world test in the container confirmed output on `/odom` and responses to straight driving, steering, and height feedback. When lifting to maximum height, the estimated speed reached about `0.87 m/s`, and residual rolling remained after release. Dynamic balance during height changes has therefore not passed validation. Use caution during operation.

`pitch_trim_height_gain_rad_per_m` can calibrate the balance-angle offset at different body heights. Its default is `0.0`. Current automated tests cover controller mixing, speed estimation, inverse-kinematics limits, and UI input. Short simulation runs showed driving and steering responses. Continued rolling after lifting indicates that height compensation and lift dynamics still need tuning. Disturbance recovery, repeated runs, and GUI integration have not been validated.

## Main Interfaces and Configuration

| Direction | ROS 2 interface | Description |
| --- | --- | --- |
| Input | `/imu` · `sensor_msgs/msg/Imu` | Body orientation and pitch rate |
| Input | `/joint_states` · `sensor_msgs/msg/JointState` | Wheel speeds and joint feedback from both legs |
| Input | `/cmd_vel` · `geometry_msgs/msg/Twist` | `linear.x` is forward speed and `angular.z` is yaw rate |
| Input | `/cmd_lift` · `std_msgs/msg/Int8` | Lift direction |
| Output | `/wheel_effort_controller/commands` · `std_msgs/msg/Float64MultiArray` | Left and right wheel torques |
| Output | `/leg_trajectory_controller/joint_trajectory` · `trajectory_msgs/msg/JointTrajectory` | Symmetric leg-pose trajectory |
| Output | `/odom` · `nav_msgs/msg/Odometry` | Linear velocity, yaw rate, planar odometry, and estimated body height |
| Service | `/world/empty/control` · `ros_gz_interfaces/srv/ControlWorld` | Start Gazebo and pause it on a fault |

Parameters are in `config/balance.yaml`, including balance gains, track width, motion limits, command timeout, leg length, and body-height range. Override the balance parameters with `balance_params:=/path/to/file.yaml`. Model geometry parameters must stay consistent with `prodev_model/config/physical_params.yaml`.

## Build and Test

Run these commands inside the Docker container.

```bash
cd /ros2_ws
source /opt/ros/jazzy/setup.bash
colcon build --packages-up-to prodev_control_ui Prodev_bringup --symlink-install
source install/setup.bash
colcon test --packages-select prodev_control prodev_control_ui Prodev_bringup --return-code-on-test-failure
colcon test-result --verbose
```

Unit tests cover quaternion and wheel-speed estimation, differential steering torque, balance control, leg-height inverse kinematics, UI height feedback, and disabling jump control in the integrated launch.

For the controller design and state-machine details, see [Control Design](doc/control_design.md) and [Controller Implementation](doc/balancer_implementation.md).
