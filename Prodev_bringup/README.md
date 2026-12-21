# Wheel-leg control bringup

> English | [简体中文](README_CN.md) | [Project README](../README.md)

The integrated launch starts the wheel-leg model in an empty Gazebo world without the pose-test rail, the balance controller, the Gazebo GUI, and the Qt teleoperation window.

```bash
ros2 launch Prodev_bringup wheel_leg_control.launch.py
```

The launch uses the balance controller defaults from `prodev_control/config/balance.yaml`. A different parameter file can be selected with `balance_params:=/path/to/file.yaml`.

Hold `W` or `S` to drive, `A` or `D` to turn, and `Q` or `E` to change the target body height while stopped. Space stops motion. The speed sliders span 0–0.50 m/s and 0–1.50 rad/s. The jump control is disabled in this wheel-leg launch because jump and landing control are not implemented.

The console displays linear speed, angular speed, and `base_link` height from `/odom`. Close the console or press Space to clear held commands. Stop the launch with `Ctrl+C`.
