# Prodev 轮腿机器人遥控界面

> **[English](teleop_ui.md) | 简体中文 | [项目 README](../../README.md)**

Qt 遥控界面为轮腿机器人提供驾驶、升降和跳跃请求输入，并显示控制节点发布的里程计。集成启动已连接轮腿平衡、驾驶、停车后升降和高度反馈。跳跃控制仍未实现，集成启动会禁用跳跃按钮。

![轮腿机器人遥控界面原型](ui/teleop-console.svg)

[打开可编辑的 SVG 原型](ui/teleop-console.svg)

## 输入与显示

| 输入 | 行为 |
| --- | --- |
| `W` / `S` | 请求正向 / 反向线速度 |
| `A` / `D` | 请求左转 / 右转角速度，可与线速度组合 |
| `Q` / `E` | 机器人停车且车轮停稳后，请求升高 / 降低目标机身高度 |
| 空格或中央停车键 | 发送停车及停止升降命令 |
| `J` 或跳跃按钮 | 发布一次跳跃请求。跳跃控制尚未实现 |
| 速度滑块与方向键 | 调整线速度和角速度的目标幅值 |

默认线速度幅值为 `0.20 m/s`，范围为 `0–0.50 m/s`。默认角速度幅值为 `0.60 rad/s`，范围为 `0–1.50 rad/s`。按键松开、窗口失焦或关闭时，界面会清除输入并发送零值。

窗口读取 `/odom` 后显示带符号的线速度、角速度和机身高度。超过 1 秒未收到新消息时显示反馈超时。

## ROS 2 接口

| 方向 | 接口 | 用途 |
| --- | --- | --- |
| 界面到控制器 | `/cmd_vel` · `geometry_msgs/msg/Twist` | `linear.x` 和 `angular.z` 表示线速度与偏航角速度目标 |
| 界面到控制器 | `/cmd_lift` · `std_msgs/msg/Int8` | `1` 上升、`-1` 下降、`0` 停止调节 |
| 界面到控制器 | `/cmd_jump` · `std_msgs/msg/Empty` | 请求一次跳跃 |
| 控制器到界面 | `/odom` · `nav_msgs/msg/Odometry` | 反馈线速度、角速度和估算机身高度 |

集成启动入口为 `Prodev_bringup/wheel_leg_control.launch.py`。控制器在故障或关键反馈超时时清零轮力矩并请求暂停 Gazebo。升降期间动态平衡仍需继续验证，已观察到升降到高处后残余滚动。界面控件和话题行为由 `prodev_control_ui` 实现。

## 启动

从仓库根目录构建并启动带图形界面的开发容器。

```bash
bash scripts/docker_run.sh --build --gui --dev
```

启动轮腿仿真、平衡控制和遥控界面。

```bash
source /opt/ros/jazzy/setup.bash
cd /ros2_ws
colcon build --symlink-install --packages-up-to prodev_control_ui Prodev_bringup
source install/setup.bash
ros2 launch Prodev_bringup wheel_leg_control.launch.py
```

## 后续开发

当前 `main` 已包含平衡控制、状态估计、轮腿里程计、驾驶和停车后升降。后续先验证重复运行、扰动恢复和高度变化下的平衡补偿，再实现跳跃与落地控制。SLAM 与 Nav2 集成安排在轮腿雷达、里程计和 TF 链路验收之后，详见[开发路线图](../../docs/ROADMAP_CN.md)。
