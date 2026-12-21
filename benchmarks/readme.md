# Wheel-Leg Robot Performance Records

> **English | [简体中文](readme_CN.md) | [Project README](../README.md)**

This directory stores reproducible experiment data. Record results only after the related interfaces and control behavior have entered the main branch.

## Experiment Metadata

- Source commit and parameter files
- ROS 2 and Gazebo versions
- Physics engine and simulation step size
- Actual control and sensor frequencies
- Robot initial pose, leg length, and wheel configuration
- Experiment duration and external disturbances

## Planned Measurements

| Area | Measurements |
| --- | --- |
| Balance | Pitch error, settling time, drift, wheel torque, and repeatability of disturbance recovery |
| Driving | Forward and reverse tracking error, turning response, stopping distance, and wheel slip |
| Lifting | Height tracking, residual rolling, pitch response, and recovery at each height |
| Jumping | Takeoff consistency, airborne attitude, landing contact, and recovery success rate |
| SLAM | Mapping stability, localization drift, CPU, and memory after wheel-leg sensors and odometry are connected |

SLAM metrics from earlier simulations do not represent current wheel-leg platform performance. Establish a new baseline after validating the wheel-leg `/scan`, `/odom`, and TF links.
