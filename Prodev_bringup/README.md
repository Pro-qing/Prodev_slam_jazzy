# Wheel-leg control bringup

> English | [简体中文](README_CN.md) | [Project README](../README.md)

The integrated launch starts the wheel-leg model in an empty Gazebo world without the pose-test rail, the balance controller, the Gazebo GUI, and the Qt teleoperation window.

```bash
ros2 launch Prodev_bringup wheel_leg_control.launch.py
```

To start the complete simulation with the configured RViz2 view, use:

```bash
ros2 launch Prodev_bringup wheel_leg_rviz.launch.py
```

This entry point loads the full-robot RViz configuration, enables simulation time, and displays `/mid360/points`. Use `base_link` as the Fixed Frame and keep `Decay Time` at `0` while validating a single scan. `Prodev_model/launch/demo_launch.launch.py` is a model preview only. It does not start Gazebo, the MID360 sensor, or the point-cloud bridge.

The simulated MID-360 uses local `+Z` as its scan rotation axis and local `+X` as its forward reference. The robot configuration keeps the sensor level, and the point-cloud frame is `mid360_link`.

The launch uses the balance controller defaults from `prodev_control/config/balance.yaml`. A different parameter file can be selected with `balance_params:=/path/to/file.yaml`.

Hold `W` or `S` to drive, `A` or `D` to turn, and `Q` or `E` to change the target body height while stopped. Space stops motion. The speed sliders span 0–0.50 m/s and 0–1.50 rad/s. The jump control is disabled in this wheel-leg launch because jump and landing control are not implemented.

The console displays linear speed, angular speed, and `base_link` height from `/odom`. Close the console or press Space to clear held commands. Stop the launch with `Ctrl+C`.
