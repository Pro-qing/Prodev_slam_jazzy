# Prodev 轮腿机器人开发平台

> [English](README.md) | 简体中文

Prodev 是基于 ROS 2 Jazzy 的轮腿机器人开发工作区，重点支持机器人建模、Gazebo 仿真、平衡控制、驾驶和机身升降。项目按模块组织模型、控制、遥控界面与传感器台架，供后续仿真验证和实体平台开发使用。

当前开发重点是让轮腿机器人在不同腿长下保持稳定，并验证驾驶、升降和故障保护行为。Cartographer SLAM 与 Nav2 是后续平台能力，待机载传感器、轮腿里程计和 TF 链路完成验证后再集成。

## 项目组成

| 模块 | 职责 |
| --- | --- |
| `prodev_model` | 轮腿模型、Gazebo 接口、关节控制与状态反馈 |
| `prodev_control` | 平衡、速度与转向控制、停车后升降、状态估计和里程计 |
| `Prodev_bringup` | 组合轮腿模型、控制器和遥控界面的启动入口 |
| `prodev_control_ui` | Qt 驾驶、升降和里程计显示界面 |
| `prodev_sensor` | 独立 MID-360 Gazebo 与 RViz 测试台架 |
| `prodev_camera` | 独立 D455 风格 Gazebo 与 RViz 相机测试台架 |
| `Prodev_slam` | Cartographer 配置与历史地图，待轮腿传感器链路验证后集成 |

## 当前状态与开发方向

- 轮腿模型、平衡与驾驶控制、停稳升降和 Qt 遥控已接入 `main`。
- 已有短时静态平衡与驾驶检查记录。升降过程中仍观察到残余滚动，抗扰恢复、重复运行和完整高度范围测试仍需继续。
- 跳跃与落地控制尚未实现，轮腿模型也尚未接入机载 LiDAR `/scan`。
- D455 风格相机已在独立台架上提供 RGB、红外、深度、CameraInfo 和 optical TF 输出。相机安装到轮腿模型以及相机到机身的标定仍属于后续集成工作。
- 后续按模型与仿真接口、平衡与变腿长运动、跳跃控制、感知与 SLAM、实体部署的顺序推进。

详细目标和验收条件见[开发阶段](docs/ROADMAP_CN.md#开发阶段)，也可查看[英文路线图](docs/ROADMAP.md#development-stages)。

## 快速启动

环境为 Ubuntu 24.04、ROS 2 Jazzy 和 Gazebo Sim Harmonic。可从仓库根目录启动带 GUI 和源码挂载的开发容器。

```bash
bash scripts/docker_run.sh --gui --dev
```

进入容器后构建并启动轮腿仿真、平衡控制和遥控界面。

```bash
source /opt/ros/jazzy/setup.bash
cd /ros2_ws
colcon build --symlink-install --packages-up-to prodev_control_ui Prodev_bringup
source install/setup.bash
ros2 launch Prodev_bringup wheel_leg_control.launch.py
```

跳跃控件在此启动中禁用。升降时的动态平衡仍在验证中。

## 文档入口

### 机器人操作

- [构建并启动轮腿仿真](docs/USER_GUIDE_CN.md#构建并启动轮腿仿真) · [English](docs/USER_GUIDE.md#build-and-launch-the-wheel-leg-simulation)
- [遥控操作](docs/USER_GUIDE_CN.md#遥控操作) · [English](docs/USER_GUIDE.md#teleoperation)
- [检查运行状态](docs/USER_GUIDE_CN.md#检查运行状态) · [English](docs/USER_GUIDE.md#check-runtime-status)
- [停车与故障处理](docs/USER_GUIDE_CN.md#停车与故障处理) · [English](docs/USER_GUIDE.md#stop-and-troubleshooting)
- [仿真演示](demo/readme_CN.md) · [English](demo/readme.md)
- [Docker 脚本选项](scripts/readme_CN.md#选项) · [English](scripts/readme.md#options)

### 平台开发

- [模型与 Gazebo 控制](Prodev_model/readme_CN.md#gazebo-控制与状态反馈p0-已完成) · [English](Prodev_model/readme.md#gazebo-control-and-state-feedback-p0-complete)
- [控制与安全](Prodev_control/readme_CN.md#控制与安全) · [English](Prodev_control/readme.md#control-and-safety)
- [控制接口与配置](Prodev_control/readme_CN.md#主要接口与配置) · [English](Prodev_control/readme.md#main-interfaces-and-configuration)
- [控制器设计](Prodev_control/doc/control_design_CN.md) · [English](Prodev_control/doc/control_design.md)
- [平衡器实现说明](Prodev_control/doc/balancer_implementation_CN.md) · [English](Prodev_control/doc/balancer_implementation.md)
- [遥控输入与显示](Prodev_control_ui/doc/teleop_ui_CN.md#输入与显示) · [English](Prodev_control_ui/doc/teleop_ui.md#inputs-and-displays)
- [遥控 ROS 2 接口](Prodev_control_ui/doc/teleop_ui_CN.md#ros-2-接口) · [English](Prodev_control_ui/doc/teleop_ui.md#ros-2-interfaces)
- [MID-360 测试台架](Prodev_sensor/src/livox_lidar_simulation/README_CN.md#启动台架) · [English](Prodev_sensor/src/livox_lidar_simulation/README.md#launch-the-test-stand)
- [D455 风格相机测试台架](Prodev_sensor/src/prodev_camera/README_CN.md) · [English](Prodev_sensor/src/prodev_camera/README.md)
- [Bringup 启动入口](Prodev_bringup/README_CN.md) · [English](Prodev_bringup/README.md)
- [性能记录](benchmarks/readme_CN.md) · [English](benchmarks/readme.md)
- [开发工具](tools/readme_CN.md) · [English](tools/readme.md)

### 项目计划与维护

- [开发阶段](docs/ROADMAP_CN.md#开发阶段) · [English](docs/ROADMAP.md#development-stages)
- [SLAM 与导航集成](docs/ROADMAP_CN.md#5-集成感知slam-与导航) · [English](docs/ROADMAP.md#5-integrate-perception-slam-and-navigation)
- [工程版本](docs/VERSIONING_CN.md#工程版本) · [English](docs/VERSIONING.md#project-version)
- [分支与合并](docs/VERSIONING_CN.md#分支与合并) · [English](docs/VERSIONING.md#branches-and-merging)
- [准备发布](docs/RELEASE_CN.md#2-准备发布-pr) · [English](docs/RELEASE.md#2-prepare-a-release-pr)
- [贡献指南](CONTRIBUTING_CN.md) · [English](CONTRIBUTING.md)
- [更新日志](CHANGELOG_CN.md) · [English](CHANGELOG.md)
- [问题报告模板](.github/ISSUE_TEMPLATE/bug_report.md)
- [功能请求模板](.github/ISSUE_TEMPLATE/feature_request.md)
- [Pull request 模板](.github/PULL_REQUEST_TEMPLATE.md)

### 历史发布说明

- [v0.0.3 发布说明](docs/v0.0.3_release_CN.md) · [English](docs/v0.0.3_release.md)
- [v0.1.0 发布说明](docs/v0.1.0_release_CN.md) · [English](docs/v0.1.0_release.md)

## 许可证

本项目采用 [GNU General Public License v3.0](LICENSE)。
