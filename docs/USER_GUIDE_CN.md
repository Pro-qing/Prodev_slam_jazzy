# Prodev 轮腿机器人操作手册

> [English](USER_GUIDE.md) | **简体中文** | [项目 README](../README.md)

本手册说明如何启动当前轮腿整车仿真、使用 Qt 遥控界面、检查主要 ROS 2 接口并处理常见启动问题。模型导轨实验、MID-360 台架和 D455 风格相机台架操作见各自的专用说明。

## 环境准备

项目使用 ROS 2 Jazzy 和 Gazebo Sim Harmonic。推荐从仓库根目录运行 Docker 开发容器。图形启动需要主机支持 Docker GUI 转发，Docker 脚本的选项和环境要求见[脚本说明](../scripts/readme_CN.md)。

```bash
bash scripts/docker_run.sh --gui --dev
```

## 构建并启动轮腿仿真

进入容器后执行以下命令。首次构建或源码更新后需要重新构建。

```bash
source /opt/ros/jazzy/setup.bash
cd /ros2_ws
colcon build --symlink-install --packages-up-to prodev_control_ui Prodev_bringup
source install/setup.bash
ros2 launch Prodev_bringup wheel_leg_control.launch.py
```

该入口启动空白 Gazebo 世界、轮腿模型、平衡控制和 Qt 遥控界面。跳跃控件会被禁用，因为跳跃与落地控制尚未实现。保持启动终端运行，结束时在该终端按 `Ctrl+C`。

## 遥控操作

| 输入 | 行为 |
| --- | --- |
| `W` / `S` | 前进 / 后退 |
| `A` / `D` | 左转 / 右转，可与前进或后退组合 |
| `Q` / `E` | 机器人停车且车轮停稳后升高 / 降低目标机身高度 |
| 空格或中央停车键 | 停止行驶并停止升降 |
| 速度滑块与方向键 | 调整线速度和角速度目标幅值 |

线速度范围为 `0–0.50 m/s`，角速度范围为 `0–1.50 rad/s`。松开方向键、窗口失焦或关闭遥控窗口时，界面会清除输入并发送零值。控制器在收到零速目标且确认车轮停稳后才允许升降。

## 检查运行状态

在另一个已加载工作区的容器终端中运行以下命令。

```bash
source /opt/ros/jazzy/setup.bash
source /ros2_ws/install/setup.bash
ros2 control list_controllers --claimed-interfaces
ros2 topic echo /imu --once
ros2 topic echo /joint_states --once
ros2 topic echo /odom --once
```

关节状态广播器、腿部轨迹控制器和轮力矩控制器应处于 `active`。`/imu`、`/joint_states` 和 `/odom` 应能收到新消息。遥控界面从 `/odom` 显示线速度、角速度和估算机身高度。

## 停车与故障处理

- 正常结束时先按空格停车，再在启动终端按 `Ctrl+C` 结束整套仿真。
- 控制器检测到 IMU 或关节反馈超时、姿态越界或轮速超限时，会清零轮力矩并请求暂停 Gazebo。该故障不会自动复位。检查启动终端中的故障原因，修复问题后重新启动。
- 若遥控没有响应，先检查三个控制器是否为 `active`，再确认 `/imu`、`/joint_states` 和 `/odom` 是否持续更新。
- 升降过程中仍观察到残余滚动。当前变腿长运动和完整高度范围内的平衡尚未通过验证，操作时保持低速并观察机身与里程计反馈。

## 其他操作说明

- [模型预览与测试导轨实验](../Prodev_model/readme_CN.md)
- [MID-360 独立仿真台架](../Prodev_sensor/src/livox_lidar_simulation/README_CN.md)
- [D455 风格独立相机仿真台架](../Prodev_sensor/src/prodev_camera/README_CN.md)
- [控制器参数、话题与安全行为](../Prodev_control/readme_CN.md)
- [遥控界面按键与话题说明](../Prodev_control_ui/doc/teleop_ui_CN.md)
