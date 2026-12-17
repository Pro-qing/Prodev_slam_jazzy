# Prodev Control

## 1. 功能包简介

`prodev_control` 负责规划双轮轮腿机器人的状态估计、平衡和行驶控制。当前交付为 **P1.0 工程骨架和设计文档**。可以独立构建、安装和查询功能包，暂时没有可运行的节点或启动文件。

## 2. 开发环境

构建空包需要 ROS 2 Jazzy、`colcon`、`ament_cmake` 和支持 C++17 的编译器。后续仿真联调使用 Gazebo Harmonic 和 `ros2_control`。

## 3. 项目目录结构

```text
Prodev_control/
├── CMakeLists.txt
├── package.xml
├── readme.md
├── config/                  控制参数与限制
├── include/prodev_control/   algorithm/、controller/、estimator/、common/
├── src/                     algorithm/、controller/、estimator/、nodes/
├── launch/                  启动文件
├── test/                    算法与接口测试
└── doc/
    ├── 方案.md
    └── images/              仿真截图与实验曲线
```

预留目录用 `.gitkeep` 保留，加入实际文件后可移除对应占位文件。

## 4. 功能模块划分

| 模块 | 预期职责 | 输入与输出 |
| --- | --- | --- |
| `algorithm` | 独立于 ROS 的控制算法与滤波器 | 误差、采样间隔 → 控制量或滤波值 |
| `estimator` | 统一坐标系、时间戳和单位 | IMU、关节测量 → 姿态和速度 |
| `controller` | 管理运行状态，计算平衡和转向力矩 | 运动目标、状态估计 → 左右轮力矩 |
| `common` | 共享状态、单位约定和数据结构 | 供算法、估计器和控制器共同使用 |
| `nodes` | 接入 ROS 2，调度控制循环并发布结果 | 消息与内部数据结构间的转换 |

## 5. 与其他功能包的关系

- `prodev_model` 提供模型和 Gazebo 适配，已支持六个腿部关节的位置控制和八个关节的状态反馈。两轮目前可自由滚动。
- `prodev_control` 将使用模型反馈维持平衡，在无遥控输入时保持零目标速度。
- `prodev_control_ui` 提供 Qt 操作界面，发送驾驶请求并显示里程计反馈。

## 6. ROS 2 通信接口规划

本包将读取 `/imu`、`/joint_states` 和 `/cmd_vel`，向双轮力矩控制器下发指令，并向遥控台提供 `/odom`。腿部轨迹和跳跃请求留到后续阶段。各话题的消息类型、方向及现状见[技术方案](doc/方案.md)第 6 节。

## 7. 编译方法

在安装了 Jazzy 且能看到本包源码的工作区根目录执行以下命令。仓库默认的 Docker 镜像和 `--dev` 挂载列表尚未包含本包。

```bash
source /opt/ros/jazzy/setup.bash
colcon list --packages-select prodev_control
colcon build --packages-select prodev_control
source install/setup.bash
ros2 pkg prefix --share prodev_control
```

最后一条命令应返回包的共享目录，其中包含 `readme.md` 和 `doc/方案.md`。`ros2 pkg executables prodev_control` 在此阶段应无输出。

## 8. 开发路线图

- [x] P1.0 创建可构建的空包与方案文档。
- [ ] P1.1–P1.3 核对模型，接入 IMU 和双轮力矩接口。
- [ ] P1.4–P1.5 验证状态估计和无导轨零速平衡。
- [ ] P1.6–P1.8 接入速度与转向控制、Qt 遥控台和里程计。
- [ ] P2 研究变腿长平衡、跳跃与落地缓冲。

## 9. 技术方案与参考资料

阅读[轮腿机器人运动控制方案](doc/方案.md)了解控制框图、假设、开发顺序与实验记录模板。核对已有行为时，参照仓库中的 `Prodev_model/readme.md` 和 `Prodev_control_ui/doc/方案.md`。

## 10. 当前开发状态

P1.0 仅安装文档和包元数据，不加载控制器，也不发布或订阅话题。下一步是按方案 P1.1 检查默认腿姿的轮地接触和质心位置，并记录模型参数版本。
