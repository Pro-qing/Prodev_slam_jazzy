# 更新日志

> [English](CHANGELOG.md) | **简体中文** | [项目 README](README.md)

本项目的所有重要变更都将记录在此文件中。

## [0.1.1-pre] - 2026-12-17

### 新增
- 将主启动入口和 Docker 工作区切换到轮腿模型，移除旧差速仿真包 `Prodev_simulation` 及过时的 SLAM 一体化启动，同时保留 Cartographer 组件供后续轮腿平台集成。
- 为项目文档提供英文和简体中文版本，并从根目录 README 链接常用文档章节。
- 在 `base_link` 上配置 100 Hz Gazebo IMU 传感器，通过 `ros_gz_bridge` 将 `sensor_msgs/msg/Imu` 发布到 `/imu`，ROS 消息的 `frame_id` 设为 `base_link`，并新增 IMU 仿真世界 `wheel_leg_imu.sdf`。
- 为 `prodev_control` 增加前进速度和偏航角速度控制、指令超时、轮式里程计及可配置的速度限制。
- 增加对称腿部运动学和停稳后机身升降控制，并通过 `/odom` 发布机身高度、在 Qt 遥控台显示高度。
- 增加 Gazebo、控制器与遥控台一体化启动入口，并支持在该启动方式下禁用尚未实现的跳跃控制。
- 新增独立的 `prodev_camera` 功能包，提供 D455 风格 Gazebo Harmonic 台架、RGB、红外、深度、CameraInfo、光学 TF 和基于场景几何的深度噪声。
- 为相机包加入公开 D455 外部网格，并在保留米制 `32FC1` 深度的同时发布 `/d455/depth/image_color` RGB 彩色深度可视化话题。

### 变更
- 扩展 `prodev_model` README，补充控制实验设计、操作步骤、观测指标、预期结果和验收标准。
- 在 Gazebo 中测试左右轮的正、反向力矩指令，确认对应关节的位置和速度响应，并观察到发送零力矩指令后轮速回到约零。
- 更新控制、系统启动和遥控文档，并扩展控制器与 Qt 测试，覆盖行驶、转向和机身高度反馈。
- 记录升降期间观察到的残余滚动，以及仍待完成的仿真验证场景。
- 更新双语项目指南、相机功能包 README、发布检查和 Pull Request 模板，补充独立相机台架的使用流程。

## [0.1.0] - 2026-12-16

### 新增
- 增强 `prodev_control_ui` 遥控功能包，新增轮腿机器人机身升降控制、键盘动态调速及独立 Launch 启动支持。
- 新增 `/cmd_lift` 控制话题，支持行驶与机身升降组合控制。
- 新增工程与 ROS 功能包的独立版本检查、Docker 发布测试，以及发布 PR 合并并复核通过后的自动打标签和发布流程。
- 新增 `prodev_control` 功能包基础框架和轮腿运动控制方案文档。
- 预留状态估计、控制算法、控制器、ROS 2 节点、配置、启动文件和测试目录；本次不加入运行时控制代码。
- 新增双轮轮腿机器人参数化 URDF/Xacro 模型。
- 新增轮腿机器人 RViz 可视化与 Gazebo 仿真支持。
- 集成 ros2_control 与 gz_ros2_control 控制框架。
- 实现六个腿部关节的位置控制和八个关节的状态反馈。
- 实现测试导轨模式下的初始姿态保持与蹲起动作。
- 完善仿真时钟、动态 TF 和 Docker 开发环境。
- 新增 `prodev_sensor` 的 MID-360 装配模型、点云桥接和独立的 Gazebo/RViz 台架。
- 新增 Qt 车辆遥控台 `prodev_control_ui`，支持使用 `WASD` 或鼠标驾驶、调节目标速度，并查看 `/odom` 反馈的实测线速度和角速度。按空格或窗口失焦时立即发送零速度指令。
- 新增「跳越」按钮和 `J` 快捷键。每次按下向 `/cmd_jump` 发布一条 `std_msgs/msg/Empty` 请求，长按只触发一次，行驶中也可触发。
- Docker 镜像包含遥控台，`--dev` 模式支持挂载其源码。可在容器内运行 `ros2 run prodev_control_ui teleop_ui` 启动窗口。

## [0.0.3] - 2026-07-05

### 新增
- 添加 `Prodev_slam` SLAM 功能包，集成 Cartographer 2D 建图算法。
- 添加 `cartographer.launch.py` 启动文件，自动加载 Cartographer 节点和 rviz2 可视化。
- 添加 `slam_sim.launch.py` 仿真 SLAM 一体化启动文件。
- 添加 `cartographer_2d.lua` Cartographer 2D 建图参数配置。
- 添加 `rviz/cartographer.rviz` SLAM 可视化配置文件（Map、LaserScan、RobotModel、TF）。
- 添加 `Prodev_slam/maps/map.pbstream` 已保存的 Cartographer 地图文件。
- 添加后万向轮（rear caster）到机器人模型，提升运动稳定性。
- 添加 SLAM 建图完整流程说明（键盘控制、地图保存）到 README。
- 添加机器人模型描述和传感器配置说明到 README。
- 添加 NVIDIA Container Toolkit 环境要求说明到 README。
- `docker_run.sh` 添加 `--no-cache` 独立参数，源码有变更时强制无缓存构建。
- 使用二进制 `ros-jazzy-cartographer-ros` 和 `ros-jazzy-cartographer-rviz` 包，替代源码编译。
- 更新 `Prodev_slam/CMakeLists.txt` 安装规则，包含 `maps` 目录。

### 变更
- 更新 README 保存地图部分，使用 Cartographer 服务替代 nav2_map_server。
- 配置 DiffDrive 插件 `odom_frame_id` 和 `child_frame_id`，消除 Gazebo `robot/` 前缀问题。
- 恢复 ros_gz_bridge TF 桥接（`/tf@tf2_msgs/msg/TFMessage[gz.msgs.Pose_V`）。
- 恢复 Cartographer 配置 `provide_odom_frame = false` 和 `published_frame = "odom"`。
- 更新 `cartographer.launch.py` 自动启动 rviz2 可视化。
- 更新 Dockerfile，添加 Cartographer 相关依赖。
- 统一所有功能包版本号为 `0.0.3`。

### 修复
- 修复 DiffDrive 插件缺少 TF 桥接：添加 `<tf_topic>/tf</tf_topic>`，使 `odom → base_link` TF 发布到 ROS。
- 修复 IMU 帧偏移问题：`imu_joint` origin 改为 `xyz="0 0 0"`，使 IMU 帧与 `base_link` 位置重合。
- 修复 rviz Map 显示项 QoS Durability Policy 从 Volatile 改为 Transient Local，解决地图不显示问题。
- 修复 rviz 配置缺少 Interact 工具和 RobotModel 显示项。
- 修复 `rviz/cartographer.rviz` 中 Panel 类名错误，使用正确的 ROS2 Jazzy 类名。
- 修复机器人驱动轮轴方向，纠正前进方向。

## [0.0.2] - 2026-06-30

### 新增
- 在仓库根目录添加生产环境 `Dockerfile`，用于构建独立运行的 Docker 镜像。
- 添加 `scripts/docker_run.sh` 脚本，支持 `--build`、`--gui`、`--dev`、`--mirror`、`--wsl` 选项。
- 支持通过 `--build-arg MIRROR=ustc` 使用中国科学技术大学 apt 镜像源，加速国内构建。
- 添加 VS Code Dev Container 开发容器配置（`.devcontainer/`）。
- 添加 `Prodev_bringup` 顶层系统启动功能包。
- 添加用于 SLAM 仿真的 `slam_maze.world` 迷宫地图。
- 支持通过 `world` 启动参数选择 Gazebo 世界文件。
- 添加 `sensor_tf.launch.py` 用于传感器静态标定 TF 发布。
- 添加 GitHub Issue 和 Pull Request 模板。
- 添加 `CONTRIBUTING.md` 贡献指南。
- 添加 `LICENSE`，采用 GNU General Public License v3.0 (GPL-3.0) 开源协议。
- 扩展 `slam_maze.world` 迷宫地图，添加新的外部边界和内部结构元素。
- 在扩展迷宫区域添加内部 Z 字形隔墙。

### 变更
- 调整项目目录结构。
- 完善 `Prodev_simulation` 功能包的 `package.xml` 和 `CMakeLists.txt`。
- 更新 `gazebo_sim.launch.py`，使用 `Prodev_simulation` 和 `Prodev_bringup` 功能包。
- 更新 README，添加 Docker 构建/运行说明、镜像源选择和 WSL2 注意事项。
- 更新 `.gitignore`，添加常见的 ROS2/IDE/系统文件忽略规则。
- 重构 `Prodev_simulation` 功能包，使其成为自包含的功能包。

### 修复
- 修复 `gz sim` 启动命令，移除无效的 `-f` 参数。
- 修复 `Prodev_bringup` 功能包，移除不存在的 config/rviz 目录引用。
- 调整机器人在 `slam_maze.world` 中的初始生成位置，避免与墙壁干涉。
- 调整扩展迷宫区域新内墙的位姿和尺寸，避免碰撞问题。

## [0.0.1] - 2026-06-25

### 新增
- 初始项目结构。
- 基础的 `Prodev_simulation` 功能包，包含 URDF、启动文件和空 Gazebo 世界。
- 项目文档（README、docs）。
