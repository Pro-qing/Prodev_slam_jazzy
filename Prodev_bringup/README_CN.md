# 轮腿控制启动说明

> [English](README.md) | 简体中文 | [项目 README](../README.md)

集成启动会在 Gazebo 空白世界中启动轮腿模型（不含姿态测试导轨）、平衡控制器、Gazebo 图形界面和 Qt 遥控窗口。

```bash
ros2 launch Prodev_bringup wheel_leg_control.launch.py
```

启动文件使用 `prodev_control/config/balance.yaml` 中的平衡控制器默认参数。可通过 `balance_params:=/path/to/file.yaml` 选择其他参数文件。

按住 `W` 或 `S` 驾驶，按 `A` 或 `D` 转向。机器人停稳时按 `Q` 或 `E` 改变目标机身高度。空格停车。速度滑块范围为 0–0.50 m/s 和 0–1.50 rad/s。此轮腿启动会禁用跳跃控件，因为跳跃与落地控制尚未实现。

控制台显示 `/odom` 提供的线速度、角速度和 `base_link` 高度。关闭控制台或按空格会清除持续按住的指令。在启动终端按 `Ctrl+C` 结束启动。
