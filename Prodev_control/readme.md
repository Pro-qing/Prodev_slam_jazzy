# Prodev Control

`prodev_control` 当前实现固定腿姿下的轮腿机器人零速自平衡。平衡节点使用 IMU 姿态和左右轮速度估算状态，通过俯仰 PD 与速度 PI 串级控制发布左右轮力矩。

本包通过 `prodev_model` 启动 Gazebo empty 世界。专用启动入口使用 Gazebo server-only 模式，不打开 Gazebo GUI、RViz 或 Qt 窗口。当前实现不包含遥控、转向、里程计和腿部动作。

## 目录结构

```text
Prodev_control/
├── config/balance.yaml
├── doc/
│   ├── 方案.md
│   └── 平衡器实现说明.md
├── include/prodev_control/
│   ├── common/balance_types.hpp
│   ├── controller/balance_controller.hpp
│   └── estimator/state_estimator.hpp
├── launch/balance_empty.launch.py
├── worlds/empty_with_imu.sdf
├── src/
│   ├── controller/balance_controller.cpp
│   ├── estimator/state_estimator.cpp
│   └── nodes/balance_controller_node.cpp
└── test/balance_core_test.cpp
```

## 环境与构建

需要 ROS 2 Jazzy、Gazebo Harmonic、`ros_gz` 和工作区中的 `prodev_model`。在开发容器中执行：

```bash
source /opt/ros/jazzy/setup.bash
cd /ros2_ws
colcon build --packages-up-to prodev_control --symlink-install
source install/setup.bash
```

如果从宿主机使用 Docker 开发模式，启动容器时使用 `scripts/docker_run.sh --dev`。该模式会挂载 `Prodev_control` 源码。

## 自动化测试

```bash
cd /ros2_ws
colcon test --packages-select prodev_control --event-handlers console_direct+
colcon test-result --verbose
```

单元测试覆盖四元数俯仰角、轮速估算、非法输入、控制器阻尼、速度积分和力矩限幅。

## 无界面运行

```bash
source /ros2_ws/install/setup.bash
ros2 launch prodev_control balance_empty.launch.py
```

Gazebo 以 `-s empty_with_imu.sdf` 启动，世界初始暂停。该空世界包含地面、IMU 与 Gazebo 运行所需系统。控制器和话题接口就绪后，控制节点解除暂停，并在收到第一组有效传感器状态后接管。发生反馈异常或倾角越界时，节点清零轮力矩、记录故障并请求暂停 Gazebo。

调参时可复制 `config/balance.yaml`，再通过 launch 参数选择副本：

```bash
ros2 launch prodev_control balance_empty.launch.py \
  balance_params:=/tmp/balance_tuning.yaml
```

首次运行应核对 IMU 倾角方向和轮力矩方向。当前增益已通过一次约 34 秒无界面静态运行检查，扰动恢复和重复仿真仍需后续验证。

## 参数和接口

主要参数位于 `config/balance.yaml`，包括轮半径、平衡角、控制频率、PD/PI 增益、速度积分限幅、力矩上限、反馈超时、倾角故障阈值和轮速故障阈值。

节点订阅 `/imu` 与 `/joint_states`，发布 `/wheel_effort_controller/commands`，使用 `/world/empty/control` 服务暂停和解除暂停。完整设计背景、实现理由和调参步骤见[平衡器实现说明](doc/平衡器实现说明.md)，架构及后续阶段见[运动控制方案](doc/方案.md)。
