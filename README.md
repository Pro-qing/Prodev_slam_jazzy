# Prodev Wheel-Leg Robot Development Platform

> English | [简体中文](README_CN.md)

Prodev is a ROS 2 Jazzy workspace for developing a wheel-leg robot. It focuses on robot modeling, Gazebo simulation, balancing, driving, and chassis-height adjustment. The workspace is organized into model, control, teleoperation, and sensor-test modules for simulation validation and future work on a physical platform.

The current priority is stable operation across different leg lengths, including driving, lifting, and fault protection. Cartographer SLAM and Nav2 remain future platform capabilities. They will be integrated after the onboard sensors, wheel-leg odometry, and TF chain have been validated.

## Project Components

| Module | Responsibility |
| --- | --- |
| `prodev_model` | Wheel-leg model, Gazebo interfaces, joint control, and state feedback |
| `prodev_control` | Balance, speed and steering control, stopped-robot lifting, state estimation, and odometry |
| `Prodev_bringup` | Launch entry points that combine the wheel-leg model, controllers, and teleoperation UI |
| `prodev_control_ui` | Qt interface for driving, lifting, and odometry display |
| `prodev_sensor` | Standalone MID-360 Gazebo and RViz test stand |
| `prodev_camera` | Standalone D455-style Gazebo and RViz camera test stand |
| `Prodev_slam` | Cartographer configuration and historical maps, pending wheel-leg sensor-chain validation |

## Current Status and Development Direction

- The wheel-leg model, balance and driving control, stopped-robot lifting, and Qt teleoperation are integrated on `main`.
- Short static-balance and driving checks have been recorded. Residual rolling has been observed during lifting. Disturbance recovery, repeated runs, and tests across the full height range remain to be completed.
- Jump and landing control are not implemented. The wheel-leg model is not yet connected to the onboard LiDAR `/scan` topic.
- The D455-style RGB, infrared, depth, CameraInfo, and optical TF streams run on a standalone camera stand. Camera mounting on the wheel-leg model and camera-to-base calibration remain future integration work.
- The next stages cover model and simulation interfaces, balance and variable-leg-length motion, jump control, perception and SLAM, and physical deployment.

See the [development roadmap](docs/ROADMAP.md#development-stages) or the [roadmap in Chinese](docs/ROADMAP_CN.md#开发阶段) for goals and acceptance criteria.

## Quick Start

The supported environment is Ubuntu 24.04, ROS 2 Jazzy, and Gazebo Sim Harmonic. From the repository root, start the development container with GUI support and source mounts.

```bash
bash scripts/docker_run.sh --gui --dev
```

Inside the container, build and launch the wheel-leg simulation, balance controller, and teleoperation UI.

```bash
source /opt/ros/jazzy/setup.bash
cd /ros2_ws
colcon build --symlink-install --packages-up-to prodev_control_ui Prodev_bringup
source install/setup.bash
ros2 launch Prodev_bringup wheel_leg_control.launch.py
```

The jump control is disabled in this launch. Dynamic balance during lifting is still under validation.

## Documentation

### Operate the Robot

- [Build and launch the wheel-leg simulation](docs/USER_GUIDE.md#build-and-launch-the-wheel-leg-simulation) · [中文版](docs/USER_GUIDE_CN.md#构建并启动轮腿仿真)
- [Teleoperation](docs/USER_GUIDE.md#teleoperation) · [中文版](docs/USER_GUIDE_CN.md#遥控操作)
- [Check runtime status](docs/USER_GUIDE.md#check-runtime-status) · [中文版](docs/USER_GUIDE_CN.md#检查运行状态)
- [Stop and troubleshoot](docs/USER_GUIDE.md#stop-and-troubleshooting) · [中文版](docs/USER_GUIDE_CN.md#停车与故障处理)
- [Simulation demo](demo/readme.md) · [中文版](demo/readme_CN.md)
- [Docker script options](scripts/readme.md#options) · [中文版](scripts/readme_CN.md#选项)

### Develop the Platform

- [Model and Gazebo control](Prodev_model/readme.md#gazebo-control-and-state-feedback-p0-complete) · [中文版](Prodev_model/readme_CN.md#gazebo-控制与状态反馈p0-已完成)
- [Control and safety](Prodev_control/readme.md#control-and-safety) · [中文版](Prodev_control/readme_CN.md#控制与安全)
- [Control interfaces and configuration](Prodev_control/readme.md#main-interfaces-and-configuration) · [中文版](Prodev_control/readme_CN.md#主要接口与配置)
- [Controller design](Prodev_control/doc/control_design.md) · [中文版](Prodev_control/doc/control_design_CN.md)
- [Balancer implementation](Prodev_control/doc/balancer_implementation.md) · [中文版](Prodev_control/doc/balancer_implementation_CN.md)
- [Teleoperation inputs and display](Prodev_control_ui/doc/teleop_ui.md#inputs-and-displays) · [中文版](Prodev_control_ui/doc/teleop_ui_CN.md#输入与显示)
- [Teleoperation ROS 2 interfaces](Prodev_control_ui/doc/teleop_ui.md#ros-2-interfaces) · [中文版](Prodev_control_ui/doc/teleop_ui_CN.md#ros-2-接口)
- [MID-360 test stand](Prodev_sensor/src/livox_lidar_simulation/README.md#launch-the-test-stand) · [中文版](Prodev_sensor/src/livox_lidar_simulation/README_CN.md#启动台架)
- [D455-style camera test stand](Prodev_sensor/src/prodev_camera/README.md) · [中文版](Prodev_sensor/src/prodev_camera/README_CN.md)
- [Bringup launch entry points](Prodev_bringup/README.md) · [中文版](Prodev_bringup/README_CN.md)
- [Performance records](benchmarks/readme.md) · [中文版](benchmarks/readme_CN.md)
- [Developer tools](tools/readme.md) · [中文版](tools/readme_CN.md)

### Plan and Maintain the Project

- [Development stages](docs/ROADMAP.md#development-stages) · [中文版](docs/ROADMAP_CN.md#开发阶段)
- [SLAM and navigation integration](docs/ROADMAP.md#5-integrate-perception-slam-and-navigation) · [中文版](docs/ROADMAP_CN.md#5-集成感知slam-与导航)
- [Project versioning](docs/VERSIONING.md#project-version) · [中文版](docs/VERSIONING_CN.md#工程版本)
- [Branches and merging](docs/VERSIONING.md#branches-and-merging) · [中文版](docs/VERSIONING_CN.md#分支与合并)
- [Release preparation](docs/RELEASE.md#2-prepare-a-release-pr) · [中文版](docs/RELEASE_CN.md#2-准备发布-pr)
- [Contributing guide](CONTRIBUTING.md) · [中文版](CONTRIBUTING_CN.md)
- [Changelog](CHANGELOG.md) · [中文版](CHANGELOG_CN.md)
- [Bug report template](.github/ISSUE_TEMPLATE/bug_report.md)
- [Feature request template](.github/ISSUE_TEMPLATE/feature_request.md)
- [Pull request template](.github/PULL_REQUEST_TEMPLATE.md)

### Historical Release Notes

- [v0.0.3 release notes](docs/v0.0.3_release.md) · [中文版](docs/v0.0.3_release_CN.md)
- [v0.1.0 release notes](docs/v0.1.0_release.md) · [中文版](docs/v0.1.0_release_CN.md)

## License

This project is licensed under the [GNU General Public License v3.0](LICENSE).
