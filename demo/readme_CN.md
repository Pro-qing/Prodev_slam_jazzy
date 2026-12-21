# 轮腿仿真演示

> **[English](readme.md) | 简体中文 | [项目 README](../README.md)**

当前整车仿真在 Gazebo 中运行轮腿模型、平衡与驾驶控制，并通过 Qt 界面提供驾驶、停车后升降和里程计显示。跳跃控件在整车启动中禁用，升降过程中的动态平衡仍需继续验证。

日常启动、遥控、接口检查和故障处理步骤见[轮腿机器人操作手册](../docs/USER_GUIDE_CN.md)。模型与测试导轨实验见[轮腿模型说明](../Prodev_model/readme_CN.md)，MID-360 测试台架见[传感器说明](../Prodev_sensor/src/livox_lidar_simulation/README_CN.md)。

`Prodev_slam/maps/map.pbstream` 是早期仿真留下的历史地图文件。轮腿平台尚未接入机载 `/scan` 和完整 SLAM TF 链路。
