# 创建轮腿模型

## 初步结构设计
```
Prodev_model/
├── config/                  # 关节名、限位、初始姿态、惯量/尺寸参数表（YAML）
│   ├── joint_limits.yaml
│   ├── physical_params.yaml
│   └── controllers.yaml     # 控制器类型、关节顺序、指令与状态接口
├── urdf/                    # 核心通用模型（URDF / Xacro）
│   ├── common_macros.xacro  # 箱体和圆柱体的惯量宏
│   ├── leg_module.xacro     # 单腿连杆、关节与轮子
│   └── wheel_leg.urdf.xacro # 顶层装配入口（通过参数控制对称/自由度/传感器）
├── meshes/                  # 视觉与碰撞网格（STL / OBJ / DAE）
│   ├── visual/
│   └── collision/
├── adapters/                # 各仿真器专用导出或补充层（按需扩充）
│   ├── mujoco/              # 生成或维护的 MJCF（.xml）及接触/执行器配置
│   ├── gazebo/              # Gazebo 仿真适配
│   │   ├── gazebo_sim.xacro       # 轮地接触参数、控制插件与可选测试导轨
│   │   ├── gz_spawn.launch.py     # 启动仿真、生成模型、桥接时钟并激活控制器
│   │   ├── wheel_leg_gazebo.xacro # Gazebo 模型入口
│   │   └── ros2_control.xacro     # 六个腿关节的位置指令和八个关节的状态接口
│   └── isaac/               # Isaac Sim 转换脚本或 USD/配置说明
├── scripts/                 # 模型校验、xacro 展开、转换与自检脚本
│   └── check_model.py
├── prodev_model/
│   └── initial_pose.py      # 初始姿态校验与生成高度计算
├── rviz/
│   └── demo.rviz
└── launch/
    └── demo_launch.launch.py
```

## 搭建通用模型时的 4 个关键原则

参数集中化（Xacro + YAML）

    把腿长、轮径、轴距、各部件质量、关节限位写在 config/*.yaml 或 Xacro 属性中，不要把魔数散落在各个 .xacro 文件里。

    轮腿式机器人通常左右对称，用参数控制 left / right 和符号（dir），改尺寸或质量时只需改一处。

明确约定坐标系与关节方向

    统一遵循 REP 103 坐标系约定（前 +X、左 +Y、上 +Z），并把每个关节的旋转轴方向（如绕 +Y 俯仰/滚转）写进注释或 joint_limits.yaml。

    轮子旋转轴朝向务必与后续轮速里程计、轮力矩映射保持一致，否则后面接仿真器时极易出现反向。

Visual 与 Collision 分离

    visual 可以使用细节更丰富的网格或外观材质；collision 尽量用简单基元（box / cylinder / sphere）或精简凸包（convex hull）。

    轮腿跳跃和触地碰撞时，精简碰撞体不仅求解更快、更不容易穿模或抖动，也更容易在不同物理引擎中保持一致表现。

先做最小可动骨架，再补细节与传感器

    第一版先把 base_link、左右腿连杆、左右轮子以及必要的质量/惯量搭出来，能顺利生成 URDF、查看 tf2 树和关节运动范围即可；等跑通基础站立、蹲起和跳跃原型后，再逐步加入 IMU、相机/雷达等传感器模块。

## 接入各类仿真器的衔接方式

- 接 Gazebo：直接复用 urdf/wheel_leg.urdf.xacro，在 adapters/gazebo/ 中补充仿真所需的物理参数、控制器配置或传感器挂载。

- 接 MuJoCo：以同一份几何与惯量参数为基础生成或编写 adapters/mujoco/*.xml（MJCF），并在其中配置适合跳跃接触求解的 solref / solimp / 摩擦与执行器（actuator）参数。

- 接 Isaac Sim：从 URDF/网格导入或转换，重点核对质量、惯量、关节驱动器参数与 USD 层级命名是否与核心模型一致。


## 在 RViz 2 中查看轮腿模型

在宿主机的仓库根目录启动支持图形界面的开发容器。如果已经进入该容器，直接执行容器内的命令。

```bash
bash scripts/docker_run.sh --gui --dev
```

首次使用或新增启动文件、控制器配置、RViz 配置后，在容器内构建模型包。

```bash
cd /ros2_ws
source /opt/ros/jazzy/setup.bash
colcon build --symlink-install --packages-select prodev_model
```

在同一个终端加载工作区并启动预览。

```bash
source /ros2_ws/install/setup.bash
ros2 launch prodev_model demo_launch.launch.py
```

这条命令会打开 **RViz 2** 和 **Joint State Publisher** 两个窗口。RViz 自动加载 `demo.rviz`，以 `base_link` 为固定坐标系显示模型。

**验证左膝联动**时，只拖动 `left_knee_pitch_joint` 滑块。左小腿应绕膝盖转动，左轮随小腿移动，机身、左大腿和右腿保持原姿态。查看完毕后，在启动终端按 `Ctrl+C` 退出。

## 检查 RViz 与 Gazebo 的初始姿态

两个启动文件共用 `config/physical_params.yaml` 的 `initial_pose`。左右腿使用相同的关节角，单位为 rad。默认 `hip_roll` 为 `0.0`，`hip_pitch` 为 `0.45`，`knee_pitch` 为 `-0.90`。轮子初始角 `wheel` 固定为 `0.0`，进入仿真后允许自由滚动。启动时会按 `config/joint_limits.yaml` 检查腿部目标角。可用 `params_file:=路径` 和 `limits_file:=路径` 指定其他配置，修改后重新启动。

### RViz 预览

默认启动时，滑块从配置角度开始。加上 `use_gui:=false` 可关闭滑块窗口，保留 RViz 和一个持续发布配置角度的节点。在另一个已加载工作区的终端执行 `ros2 topic echo /joint_states --once` 可核对八个关节角。关闭预览后再启动 Gazebo，避免两个节点同时发布 `/robot_description`。

## Gazebo 控制与状态反馈（P0 已完成）

### 启动与初始姿态

在已构建并加载工作区的开发容器中打开测试导轨。导轨只允许机身沿 Z 轴运动，便于测量蹲起时的高度变化。无图形环境下可追加 `gz_args:="-s -r empty.sdf"`。

```bash
ros2 launch prodev_model gz_spawn.launch.py pose_test_rail:=true
```

`gz_ros2_control` 按 `initial_pose` 直接初始化六个腿关节。启动脚本根据该姿态下两轮的最低点预留 5 mm 离地间隙。默认屈膝姿态下，`base_link` 的生成高度为 0.506197 m，落地稳定后约为 0.501197 m。

模型生成成功后，`spawner` 等待 Gazebo 插件提供的 `/controller_manager` 服务就绪，再按 `config/controllers.yaml` 一起激活两个控制器。保持仿真运行，在另一个宿主机终端进入同一容器。

```bash
docker exec -it prodev_jazzy_container bash
```

在容器中加载工作区并检查接口。

```bash
source /opt/ros/jazzy/setup.bash
source /ros2_ws/install/setup.bash
ros2 control list_controllers --claimed-interfaces
ros2 control list_hardware_interfaces
ros2 topic info /joint_states --verbose
ros2 topic echo /joint_states --once
ros2 topic echo /clock --once
gz model -m wheel_leg_robot -p
gz topic -e -n 1 -t /world/empty/model/wheel_leg_robot/joint_state
```

`joint_state_broadcaster` 和 `leg_trajectory_controller` 均应为 `active`。腿部控制器占用六个 `position` 指令接口，左右轮只提供状态反馈，可自由滚动。

| ROS 2 话题 | 用途 |
|---|---|
| `/clock` | `clock_bridge` 从 Gazebo 单向桥接仿真时间，`robot_state_publisher` 使用仿真时钟 |
| `/joint_states` | 仅由 `joint_state_broadcaster` 发布八个关节的位置和速度，控制器管理器更新频率为 100 Hz |
| `/leg_trajectory_controller/joint_trajectory` | 接收包含全部六个腿关节的 `trajectory_msgs/msg/JointTrajectory` |
| `/leg_trajectory_controller/controller_state` | 用 `reference.positions`、`feedback.positions`、`error.positions` 核对目标、实测值和跟踪误差 |
| `/tf` | `robot_state_publisher` 根据实际关节状态更新各连杆的相对位姿 |

导轨模式下，Gazebo 原生关节消息还包含 `initial_pose_test_rail`。与 ROS 2 对照时，按相同仿真时间戳和关节名匹配八个机器人关节，读取 `axis1.position`。导轨关节不进入 `/joint_states`。

### 六秒蹲起实验

确认两个控制器已激活，在第二个终端发送一次轨迹。`time_from_start` 是从轨迹开始累计的仿真时间，位置单位为 rad。第 2 秒和第 4 秒使用相同目标，使机器人保持蹲姿两秒，第 6 秒回到默认初始姿态。

```bash
ros2 topic pub --once /leg_trajectory_controller/joint_trajectory \
  trajectory_msgs/msg/JointTrajectory '
joint_names: [left_hip_roll_joint, left_hip_pitch_joint, left_knee_pitch_joint,
              right_hip_roll_joint, right_hip_pitch_joint, right_knee_pitch_joint]
points:
  - positions: [0.0, 0.60, -1.20, 0.0, 0.60, -1.20]
    time_from_start: {sec: 2}
  - positions: [0.0, 0.60, -1.20, 0.0, 0.60, -1.20]
    time_from_start: {sec: 4}
  - positions: [0.0, 0.45, -0.90, 0.0, 0.45, -0.90]
    time_from_start: {sec: 6}'
```

可在发送前另开已加载工作区的容器终端，分别运行以下命令观察关节反馈和轮心相对机身的位移。将 `left_wheel_link` 换成 `right_wheel_link` 可检查右轮。

```bash
ros2 topic echo /leg_trajectory_controller/controller_state --field feedback.positions --flow-style
ros2 run tf2_ros tf2_echo base_link left_wheel_link
```

### 验收记录

使用 ROS 2 Jazzy、Gazebo Harmonic 和默认参数，在导轨模式下测得以下结果。机身高度取 Gazebo 世界坐标系中的 Z 值，轮心高度取相对于 `base_link` 的 TF 平移量。

| 阶段 | 机身高度（m） | 左右轮心相对高度（m） |
|---|---:|---:|
| 初始落地 | 0.501196 | -0.416197 |
| 保持蹲姿 | 0.468148 | -0.383148 |
| 起身稳定 | 0.501196 | -0.416197 |

- 机身下降约 33.05 mm，蹲姿目标保持 2.0 s，左右轮 TF 随动作同步更新。两个控制器在运动结束后均保持 `active`。
- 运动中关节跟踪误差峰值约为 0.0136 rad。轨迹开始后第 6.7 至 7.1 秒，六个腿关节相对初始目标的最大绝对误差约为 0.0000094 rad，满足稳态误差小于 0.01 rad 的要求。
- 对齐 727 组同时刻的 ROS 2 与 Gazebo 原生关节反馈，八个关节的位置读数最大绝对差约为 0.000724 rad。

按 `Ctrl+C` 结束原启动进程，再运行 `ros2 launch prodev_model gz_spawn.launch.py` 可验证默认的无导轨模式。该模式下六个位置指令接口、八个关节的状态反馈和左右轮 TF 均可用。当前模型尚无主动平衡控制，机身可能倾倒。

## 后续开发计划（预留项）

> P1 — 机械装配存在几何问题
> P1 — 惯量仍属于简化估算
> P2 — RViz 与工程配置仍需完善

> 说明：以下内容为后续阶段预留规划与待办项，当前仅作为路线记录，尚未纳入主线实现。

### 1. 模型精细化与资产完善
- [ ] **接入 CAD 网格与真实惯量**：从 CAD 装配体导出真实质量、质心与惯量张量替换占位估算值，并完善 `meshes/visual/` 与 `meshes/collision/`（碰撞体优先使用简化几何体或凸包）。
- [ ] **自由度与机构扩展**：视控制与跳跃需求评估是否扩展更多关节自由度（如转向/偏航或闭环连杆机构的运动学等效与仿真约束处理）。
- [ ] **传感器模块接入**：在基础站立、蹲起与跳跃原型跑通后，逐步补充 IMU、轮速/关节编码器及感知传感器（相机/激光雷达等）的连杆与坐标系定义。
- [ ] **自动化模型自检脚本**：完善 `scripts/check_model.py`，自动校验 Xacro 展开、URDF 合法性、惯量正定性及关节限位配置。

### 2. 多仿真器适配层（`adapters/`）
- [ ] **MuJoCo 适配**：在 `adapters/mujoco/` 建立 MJCF（`.xml`）模型与执行器/接触参数配置，重点验证跳跃起跳、腾空姿态与落地缓冲的接触求解稳定性。
- [ ] 在 `adapters/gazebo/` 补充 **Gazebo 传感器插件**，验证新增的 ROS 2 话题与 `tf2` 变换。
- [ ] **Isaac Sim 适配**：在 `adapters/isaac/` 整理模型转换/导入流程与 USD 层级约定，核对质量、惯量与驱动参数一致性。

### 3. 轮腿跳跃控制与通信接口
- [ ] **跳跃指令与状态反馈消息**：在架构收敛后定义正式的跳跃控制与状态反馈接口（如 `jump_id`、`jump_type`、`jump_height`、`body_height`、`jump_state`、`is_airborne` 等字段）。
- [ ] **跳跃阶段与状态估计协同**：完善起跳、腾空、落地缓冲状态切换逻辑，并在腾空/触地阶段合理处理轮速里程计与姿态估计。
- [ ] **安全限幅与异常保护**：在控制层加入高度/角度/力矩限幅与中止/急停保护机制。
