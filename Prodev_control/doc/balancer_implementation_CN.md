# 轮腿平衡与运动控制实现说明

> [English](balancer_implementation.md) | 简体中文 | [项目 README](../../README.md)

本文说明 `prodev_control` 平衡、驾驶和停稳升降控制的实现结构、关键设计选择、启动方式和仿真调参步骤。Gazebo `empty` 世界中的静态平衡曾单独验证。后续空白世界冒烟测试观察到驾驶、转向与高度反馈，但升降至最大高度时出现明显轮速和残余滚动，不能视作变腿长动态平衡通过。

当前初始增益曾在一次无界面静态仿真中连续运行约 34 秒，俯仰角收敛至估算平衡角附近，估算前进速度降至零附近。后续短时驾驶和转向测试有响应，升降过程中观察到最高约 0.87 m/s 的估算速度，松开升降后仍有残余滚动。扰动恢复、不同初始姿态和变腿长下的速度闭环尚未验证。

## 运行范围

- 平衡器控制左右轮共模力矩，速度 PI 用于跟踪前进速度，偏航速度由差速轮力矩实现。
- `/cmd_vel` 默认限幅为 ±0.50 m/s 和 ±1.50 rad/s，250 ms 未收到新命令时目标回到零。
- Q/E 通过 `/cmd_lift` 调整目标高度，范围为 0.468–0.545 m。控制器仅在驾驶目标为零且轮速停稳后改变腿长，松开按键后等待左右腿都稳定再恢复驾驶。
- `/odom` 使用轮速估算平面速度和位置，并通过左右腿正运动学估算高度。高度估计假设两腿对称且车轮接触平坦地面。
- 跳跃控制未实现。独立 UI 保留跳跃请求，一体化轮腿启动会禁用该控件。
- `balance_empty.launch.py` 保持无 GUI 的 Gazebo server-only 模式。一体化 GUI、控制和 UI 启动入口为 `Prodev_bringup/wheel_leg_control.launch.py`。

## 文件与职责

| 文件 | 职责 |
| --- | --- |
| `include/prodev_control/common/balance_types.hpp` | 在估计器与控制器之间传递带单位的状态和左右轮力矩 |
| `src/estimator/state_estimator.cpp` | 归一化 IMU 四元数并估算俯仰、偏航角和纵横向轮速 |
| `src/controller/balance_controller.cpp` | 以速度误差生成俯仰参考，以俯仰 PD 计算共模力矩，并以偏航速度误差生成差模力矩 |
| `src/kinematics/leg_kinematics.cpp` | 在等长双连杆假设下进行机身高度与对称腿姿的正、逆运动学换算 |
| `src/nodes/balance_controller_node.cpp` | 管理传感器和命令超时、停车门控、腿部轨迹、里程计、Gazebo 启停和故障保护 |
| `config/balance.yaml` | 设置模型几何、平衡与转向增益、速度和高度范围、接口名称和故障阈值 |
| `launch/balance_empty.launch.py` | 无界面启动 empty 世界、模型、Gazebo 服务桥接和平衡器 |
| `test/balance_core_test.cpp` | 验证独立于 ROS 的估计器与控制器数学行为 |

## 状态估计与控制计算

模型前方为 +X、左方为 +Y、上方为 +Z。IMU 俯仰角绕 Y 轴计算，角速度使用 `angular_velocity.y`。估计器先归一化四元数，再计算

```text
pitch = asin(clamp(2 * (w*y - z*x), -1, 1))
```

左右轮速从 `/joint_states` 的 `name` 与 `velocity` 数组按 `left_wheel_joint`、`right_wheel_joint` 匹配，不依赖数组顺序。固定腿姿且两轮纯滚动时，前进速度按当前模型方案近似为

```text
speed = wheel_radius * ((left_rate + right_rate) / 2 + pitch_rate)
```

前进速度按原有估算方式计算

```text
forward_speed = wheel_radius * ((left_rate + right_rate) / 2 + pitch_rate)
```

偏航角速度由差速轮速估算

```text
yaw_rate = wheel_radius * (right_rate - left_rate) / wheel_track_width
```

速度估计在打滑、腾空或腿部运动时不可靠。升降期间速度 PI 被暂停，俯仰平衡环仍保持运行。

控制器计算速度误差 `target_speed - measured_speed`，使用 PI 积分项生成有限幅俯仰修正。最终俯仰参考等于静态平衡角加速度修正。内环计算

```text
wheel_torque = pitch_kp * (pitch - pitch_reference)
             + pitch_kd * pitch_rate
```

俯仰环产生左右轮共模力矩，偏航速度环将左右轮力矩差分混合进输出。每个轮端力矩都独立限幅，并在力矩或俯仰修正已经饱和且积分继续加深饱和时冻结速度积分。`pitch_trim_height_gain_rad_per_m` 为可调高度补偿，默认零，需要基于仿真校准。

模型文档估算默认腿姿下的静态平衡角约为 `+0.0419 rad`。这是由当前几何和质量参数推算的起点，需通过静态仿真核验。`wheel_effort_sign` 可设为 `1` 或 `-1`，用于修正模型关节力矩符号。

## 启动顺序与故障动作

Gazebo 初始以 `gz sim -s empty_with_imu.sdf` 启动。该世界只有地面、光源、物理、IMU 和 Gazebo 基础系统。`-s` 只运行服务端，且没有 `-r`，因此世界初始暂停。启动器同时运行控制器装载和控制节点，并桥接 `/world/empty/control` 服务。

控制节点使用墙钟定时器等待 IMU、关节状态、轮力矩控制器订阅端和世界控制服务都已可用。`ros2_control` 的控制器切换需要 Gazebo 推进仿真步，因此世界解除暂停后控制器才完成激活。ROS 仿真时钟开始前不会产生新的传感器测量，控制器在收到第一组有效 IMU 和关节反馈后才输出力矩。

进入平衡状态后，控制周期由 ROS 仿真时钟驱动。另一个墙钟监视器检查反馈时效，即使仿真时间停止推进也能够运行。发生 IMU 或关节反馈超时、姿态无效、倾角达到故障阈值或轮速达到保护上限时，节点发布零轮力矩、记录原因并请求暂停世界。轮速故障阈值低于模型配置的 30 rad/s 速度限制。故障后需要人工检查并重新启动，节点不会自行复位。

## 构建、测试和运行

以下命令在 Jazzy 开发容器中执行。`scripts/docker_run.sh --dev` 会将本包源码挂载到 `/ros2_ws/src/Prodev_control`。

```bash
source /opt/ros/jazzy/setup.bash
cd /ros2_ws
colcon build --packages-up-to prodev_control --symlink-install
source install/setup.bash
colcon test --packages-select prodev_control --event-handlers console_direct+
colcon test-result --verbose
```

运行仿真只需一条命令：

```bash
ros2 launch prodev_control balance_empty.launch.py
```

该入口固定使用无 GUI 的 Gazebo server-only 模式，不启动 RViz 或 Qt 窗口。节点和 Gazebo 日志输出到当前终端。启动期间可在另一个终端检查话题：

```bash
ros2 topic echo --once /imu
ros2 topic echo --once /joint_states
ros2 topic info /wheel_effort_controller/commands
ros2 service list | grep /world/empty/control
```

## 调参步骤

每次只调整一个参数，并记录配置副本、峰值倾角、稳态漂移、最大轮力矩和是否触发故障。建议先复制参数文件，修改副本后再运行：

```bash
cp /ros2_ws/src/Prodev_control/config/balance.yaml /tmp/balance_tuning.yaml
```

如果工作区内包路径不同，可用 `ros2 pkg prefix --share prodev_control` 找到安装后的共享目录，并复制该目录中的 `config/balance.yaml`。通过 launch 参数指定调参副本：

```bash
ros2 launch prodev_control balance_empty.launch.py balance_params:=/tmp/balance_tuning.yaml
```

按以下顺序调节：

1. **确认方向**。用 IMU 与模型状态核对零位和正负倾斜方向。先把速度增益设为零，以较小的 `pitch_kp`、`pitch_kd` 开始。轻微前倾时检查左右轮指令是否产生恢复倾角的趋势。若符号反向，先检查 IMU 方向，再尝试将 `wheel_effort_sign` 从 `1` 改为 `-1`。
2. **调俯仰比例项**。逐步增加 `pitch_kp`，直到轻微倾角能够得到及时恢复。若振荡明显，降低比例项或增加 `pitch_kd`。
3. **调俯仰阻尼项**。逐步增加 `pitch_kd`，观察振荡能否更快衰减。若响应变慢且力矩噪声明显，适当降低阻尼项。
4. **核对平衡角**。在不触发限幅的短时测试中观察静止俯仰角。若稳定角存在持续偏差，逐步调整 `pitch_trim_rad`，并确认 IMU 零偏。
5. **加入速度 PI**。先调小 `speed_kp`，使纵向漂移减小且不引入慢振荡，再逐步加入 `speed_ki` 消除稳态漂移。保持 `max_pitch_offset_rad` 较小，避免速度环要求过大的倾角。
6. **验证安全边界**。检查命令绝对值始终不超过 `max_wheel_torque_nm`。反馈超时、倾角达到 `tilt_fault_rad` 或轮速达到 `max_wheel_speed_rad_s` 时，确认终端记录故障并暂停仿真。不要通过放宽保护阈值掩盖错误方向或增益失稳。
7. **记录 30 秒实验**。参数确认后，从静止初始状态运行至少 30 秒，记录俯仰角、轮速、估算速度、左右力矩和 Gazebo 仿真时间。只有实际曲线满足项目验收目标后，才能记录为稳定通过。

首轮参数 `pitch_kp=15`、`pitch_kd=2`、`speed_kp=0.15` 和 `speed_ki=0.02` 是当前仿真起始值，不代表完成抗扰调参。模型惯量、接触摩擦、IMU 安装方向和力矩符号都会影响结果。若节点因超时或倾角故障暂停，检查终端故障文本后再调整，不应让它自动重启。
