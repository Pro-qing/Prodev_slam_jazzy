# Prodev Control

> [English](readme.md) | 简体中文 | [项目 README](../README.md)

`prodev_control` 为轮腿模型提供俯仰平衡、前进速度和转向控制。节点订阅 IMU、关节状态、速度与升降指令，发布左右轮力矩、腿部关节轨迹和里程计。跳跃控制尚未实现。

## 运行

推荐在项目 Docker 开发容器中，从 `/ros2_ws` 启动完整系统。启动 Gazebo 空白世界、平衡控制、Gazebo GUI 和遥控 UI，并关闭跳跃控件。

```bash
source /opt/ros/jazzy/setup.bash
cd /ros2_ws
colcon build --packages-up-to prodev_control_ui Prodev_bringup --symlink-install
source install/setup.bash
ros2 launch Prodev_bringup wheel_leg_control.launch.py
```

`W/S` 驾驶，`A/D` 转向，`Q/E` 调整目标机身高度，空格停车。速度滑块上限为 `0.50 m/s` 和 `1.50 rad/s`。单独运行 `ros2 launch prodev_control balance_empty.launch.py` 会启动无 GUI 的平衡仿真。

## 控制与安全

- 速度目标来自 `/cmd_vel`，控制器限幅为 `±0.50 m/s` 和 `±1.50 rad/s`。差速轮速估算偏航速度，由差分轮力矩实现转向。
- `cmd_vel` 超过 250 ms 未更新时回到零速平衡。
- `/cmd_lift` 的 `1` / `-1` / `0` 分别表示上升、下降和停止调节。机身高度按 `0.02 m/s` 调整，目标范围为 `0.468–0.545 m`。
- 升降只在驾驶目标为零且车轮停稳后启动。升降期间暂停速度 PI、保持俯仰平衡并拒绝驾驶目标。松开 Q/E 后保持当前高度，待左右腿都到达目标姿态后恢复驾驶。
- `/odom` 的线速度与角速度由轮速估算。`pose.pose.position.z` 根据左右腿关节角的正运动学估算，假设双腿对称且车轮接触平坦地面。
- 发生反馈超时、倾角越界或轮速超限时，控制器清零力矩并请求暂停 Gazebo。
- 容器内短时空白世界测试已确认 `/odom`、直行、转向与高度反馈均有输出。升降至最大高度时观察到最高约 `0.87 m/s` 的估算速度，松开后仍有残余滚动，因此高度变化下的动态平衡尚未通过验证，操作时需谨慎。

`pitch_trim_height_gain_rad_per_m` 可用于校准不同机身高度下的平衡角偏置，默认值为 `0.0`。当前自动测试验证了控制器混合、速度估算、逆运动学边界和 UI 输入。短时仿真已观察到驾驶和转向响应，但升降后的持续滚动说明高度补偿与升降动态仍需调参。抗扰、重复运行和 GUI 联调尚未验证。

## 主要接口与配置

| 方向 | ROS 2 接口 | 说明 |
| --- | --- | --- |
| 输入 | `/imu` · `sensor_msgs/msg/Imu` | 机身姿态与俯仰角速度 |
| 输入 | `/joint_states` · `sensor_msgs/msg/JointState` | 轮速和两侧腿关节反馈 |
| 输入 | `/cmd_vel` · `geometry_msgs/msg/Twist` | `linear.x` 为前进速度，`angular.z` 为偏航速度 |
| 输入 | `/cmd_lift` · `std_msgs/msg/Int8` | 升降方向 |
| 输出 | `/wheel_effort_controller/commands` · `std_msgs/msg/Float64MultiArray` | 左右轮力矩 |
| 输出 | `/leg_trajectory_controller/joint_trajectory` · `trajectory_msgs/msg/JointTrajectory` | 对称腿姿轨迹 |
| 输出 | `/odom` · `nav_msgs/msg/Odometry` | 线速度、偏航速度、平面里程计和估算机身高度 |
| 服务 | `/world/empty/control` · `ros_gz_interfaces/srv/ControlWorld` | 启动和故障暂停 Gazebo |

参数位于 `config/balance.yaml`，包括平衡增益、轮距、运动限幅、命令超时、腿长和机身高度范围。平衡参数可通过 `balance_params:=/path/to/file.yaml` 覆盖。模型几何参数需与 `prodev_model/config/physical_params.yaml` 保持一致。

## 构建与测试

在 Docker 容器内执行以下命令。

```bash
cd /ros2_ws
source /opt/ros/jazzy/setup.bash
colcon build --packages-up-to prodev_control_ui Prodev_bringup --symlink-install
source install/setup.bash
colcon test --packages-select prodev_control prodev_control_ui Prodev_bringup --return-code-on-test-failure
colcon test-result --verbose
```

单元测试覆盖四元数与轮速估算、差分转向力矩、平衡控制、腿部高度逆运动学、UI 高度反馈和整合启动时的跳跃禁用。

详细设计和状态机见[运动控制方案](doc/control_design_CN.md)，实现结构、启动与调参见[平衡器实现说明](doc/balancer_implementation_CN.md)。
