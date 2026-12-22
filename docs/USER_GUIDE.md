# Wheel-Leg Robot User Guide

> **English** | [简体中文](USER_GUIDE_CN.md) | [Project README](../README.md)

This guide explains how to start the current wheel-leg simulation, use the Qt teleoperation console, inspect the main ROS 2 interfaces, and handle common startup issues. See the dedicated guides for the model test-rail experiment, MID-360 test stand, and standalone D455-style camera stand.

## Environment Setup

The project uses ROS 2 Jazzy and Gazebo Sim Harmonic. Starting the Docker development container from the repository root is recommended. GUI startup requires Docker GUI forwarding on the host. See the [script guide](../scripts/readme.md) for Docker options and environment requirements.

```bash
bash scripts/docker_run.sh --gui --dev
```

## Build and Launch the Wheel-Leg Simulation

Run these commands inside the container. Build again after the first setup or after updating source code.

```bash
source /opt/ros/jazzy/setup.bash
cd /ros2_ws
colcon build --symlink-install --packages-up-to prodev_control_ui Prodev_bringup
source install/setup.bash
ros2 launch Prodev_bringup wheel_leg_control.launch.py
```

This entry point starts an empty Gazebo world, the wheel-leg model, balance control, and the Qt teleoperation console. The jump control is disabled because jump and landing control are not implemented. Keep the launch terminal running. Press `Ctrl+C` in that terminal to stop the system.

## Teleoperation

| Input | Action |
| --- | --- |
| `W` / `S` | Drive forward / backward |
| `A` / `D` | Turn left / right, optionally combined with forward or reverse driving |
| `Q` / `E` | Raise / lower the target body height after the robot stops and the wheels settle |
| Space or the central stop button | Stop driving and lifting |
| Speed sliders and direction keys | Adjust the target linear and angular speed magnitudes |

The linear speed range is `0–0.50 m/s`, and the angular speed range is `0–1.50 rad/s`. Releasing a direction key, moving focus away from the window, or closing the console clears the input and sends zero commands. The controller only allows lifting after it receives a zero-speed target and confirms that the wheels have stopped.

## Check Runtime Status

Run these commands from another container terminal with the workspace loaded.

```bash
source /opt/ros/jazzy/setup.bash
source /ros2_ws/install/setup.bash
ros2 control list_controllers --claimed-interfaces
ros2 topic echo /imu --once
ros2 topic echo /joint_states --once
ros2 topic echo /odom --once
```

The joint state broadcaster, leg trajectory controller, and wheel torque controller should be `active`. New messages should arrive on `/imu`, `/joint_states`, and `/odom`. The teleoperation console reads `/odom` to display linear speed, angular speed, and estimated body height.

## Stop and Troubleshooting

- For a normal shutdown, press Space to stop first, then press `Ctrl+C` in the launch terminal to end the simulation.
- If the controller detects an IMU or joint feedback timeout, an out-of-range pose, or excessive wheel speed, it sets wheel torque to zero and requests that Gazebo pause. Faults do not reset automatically. Check the startup terminal for the cause, fix the issue, and restart.
- If teleoperation does not respond, first check that all three controllers are `active`, then confirm that `/imu`, `/joint_states`, and `/odom` continue to update.
- Residual rolling has been observed during lifting. Variable-leg-length motion and balancing across the full height range have not yet passed validation. Operate at low speed and watch the body and odometry feedback.

## Other Operating Guides

- [Model preview and test-rail experiment](../Prodev_model/readme.md)
- [Standalone MID-360 simulation stand](../Prodev_sensor/src/livox_lidar_simulation/README.md)
- [Standalone D455-style camera simulation stand](../Prodev_sensor/src/prodev_camera/README.md)
- [Controller parameters, topics, and safety behavior](../Prodev_control/readme.md)
- [Teleoperation inputs and topic guide](../Prodev_control_ui/doc/teleop_ui.md)
