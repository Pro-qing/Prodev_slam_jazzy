# Wheel-Leg Simulation Demo

> **English | [简体中文](readme_CN.md) | [Project README](../README.md)**

The integrated robot simulation runs the wheel-leg model and balance and driving controllers in Gazebo. A Qt UI provides driving, lift-after-stop control, and odometry display. The jump control is disabled in the integrated launch, and dynamic balance while lifting still needs validation.

For routine startup, teleoperation, interface checks, and troubleshooting, see the [wheel-leg robot user guide](../docs/USER_GUIDE.md). For the model and test-rail experiment, see the [wheel-leg model guide](../Prodev_model/readme.md). The [MID-360 test stand guide](../Prodev_sensor/src/livox_lidar_simulation/README.md) covers the sensor setup.

`Prodev_slam/maps/map.pbstream` is a historical map left from an earlier simulation. The wheel-leg platform is not yet connected to an onboard `/scan` topic or a complete SLAM TF chain.
