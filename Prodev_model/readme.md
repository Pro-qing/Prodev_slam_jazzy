# 创建轮腿模型

## 初步结构设计
```
Prodev_model/
├── config/                  # 关节名、限位、初始姿态、惯量/尺寸参数表（YAML）
│   ├── joint_limits.yaml
│   └── physical_params.yaml
├── urdf/                    # 核心通用模型（URDF / Xacro）
│   ├── common_macros.xacro           # 机身、质心、惯量宏
│   ├── leg_modele.xacro            # 单腿连杆、关节、足端轮轴宏
│   ├── wheel.xacro          # 轮子几何、转动惯量宏
│   └── wheel_leg.urdf.xacro # 顶层装配入口（通过参数控制对称/自由度/传感器）
├── meshes/                  # 视觉与碰撞网格（STL / OBJ / DAE）
│   ├── visual/
│   └── collision/
├── adapters/                # 各仿真器专用导出或补充层（按需扩充）
│   ├── mujoco/              # 生成或维护的 MJCF（.xml）及接触/执行器配置
│   ├── gazebo/              # Gazebo 物理属性、ros2_control 或传感器配置
│   └── isaac/               # Isaac Sim 转换脚本或 USD/配置说明
├── scripts/                 # 模型校验、xacro 展开、转换与自检脚本
│   └── check_model.py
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

首次使用或新增 launch、RViz 配置文件后，在容器内构建模型包。

```bash
cd /ros2_ws
colcon build --symlink-install --packages-select prodev_model
```

在同一个终端加载工作区并启动预览。

```bash
source /ros2_ws/install/setup.bash
ros2 launch prodev_model demo_launch.launch.py
```

这条命令会打开 **RViz 2** 和 **Joint State Publisher** 两个窗口。RViz 自动加载 `demo.rviz`，以 `base_link` 为固定坐标系显示模型。

**验证左膝联动**时，只拖动 `left_knee_pitch_joint` 滑块。左小腿应绕膝盖转动，左轮随小腿移动，机身、左大腿和右腿保持原姿态。查看完毕后，在启动终端按 `Ctrl+C` 退出。
# 创建轮腿模型

## 初步结构设计
```
Prodev_model/
├── config/                  # 关节名、限位、初始姿态、惯量/尺寸参数表（YAML）
│   ├── joint_limits.yaml
│   └── physical_params.yaml
├── urdf/                    # 核心通用模型（URDF / Xacro）
│   ├── common_macros.xacro           # 机身、质心、惯量宏
│   ├── leg_modele.xacro            # 单腿连杆、关节、足端轮轴宏
│   ├── wheel.xacro          # 轮子几何、转动惯量宏
│   └── wheel_leg.urdf.xacro # 顶层装配入口（通过参数控制对称/自由度/传感器）
├── meshes/                  # 视觉与碰撞网格（STL / OBJ / DAE）
│   ├── visual/
│   └── collision/
├── adapters/                # 各仿真器专用导出或补充层（按需扩充）
│   ├── mujoco/              # 生成或维护的 MJCF（.xml）及接触/执行器配置
│   ├── gazebo/              # Gazebo 物理属性、ros2_control 或传感器配置
│   │   ├── gazebo_sim.xacro       # Gazebo 摩擦/刚度/插件标签（按需引入）
│   │   ├── gz_spawn.launch.py     # 启动 Gazebo 世界并生成轮腿模型
│   │   ├── wheel_leg_gazebo.xacro
│   │   └── ros2_control.xacro       
│   └── isaac/               # Isaac Sim 转换脚本或 USD/配置说明
├── scripts/                 # 模型校验、xacro 展开、转换与自检脚本
│   └── check_model.py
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

首次使用或新增 launch、RViz 配置文件后，在容器内构建模型包。

```bash
cd /ros2_ws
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

### Gazebo 验证

在上面已构建并加载工作区的开发容器中，显式打开测试导轨。导轨只允许机身沿 Z 轴运动，便于核对腿部角度和轮底接地情况。无图形环境下可追加 `gz_args:="-s -r empty.sdf"`。

```bash
ros2 launch prodev_model gz_spawn.launch.py pose_test_rail:=true
```

Gazebo 的第一帧从关节零位开始。启动脚本在零位到目标角之间采样，根据两侧轮底最低点和 5 mm 间隙计算生成高度。默认尺寸下，直腿时轮底低于 `base_link` 0.545 m，因此生成高度为 0.550 m。随后 `JointTrajectoryController` 持续控制六个腿部关节。默认配置下，仿真运行约 3 秒后，机身高度应接近 0.501 m，各腿部关节与目标角的误差应小于 0.01 rad。

在另一个已加载工作区的终端查看机身位姿和导轨模式下发布的 Gazebo 关节状态。对照 `joint.name` 读取 `axis1.position`。

```bash
gz model -m wheel_leg_robot -p
gz topic -e -n 1 -t /world/empty/model/wheel_leg_robot/joint_state
```

直接运行 `ros2 launch prodev_model gz_spawn.launch.py` 时默认关闭导轨。当前模型没有主动平衡控制，机身会倾倒。

## 后续开发计划（预留项）

> P0 — Gazebo 缺少控制与状态反馈链路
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
- [ ] **Gazebo 适配**：在 `adapters/gazebo/` 补充物理属性、传感器插件与 `ros2_control` 接口配置，验证完整 ROS 2 话题与 `tf2` 链路。
- [ ] **Isaac Sim 适配**：在 `adapters/isaac/` 整理模型转换/导入流程与 USD 层级约定，核对质量、惯量与驱动参数一致性。

### 3. 轮腿跳跃控制与通信接口
- [ ] **跳跃指令与状态反馈消息**：在架构收敛后定义正式的跳跃控制与状态反馈接口（如 `jump_id`、`jump_type`、`jump_height`、`body_height`、`jump_state`、`is_airborne` 等字段）。
- [ ] **跳跃阶段与状态估计协同**：完善起跳、腾空、落地缓冲状态切换逻辑，并在腾空/触地阶段合理处理轮速里程计与姿态估计。
- [ ] **安全限幅与异常保护**：在控制层加入高度/角度/力矩限幅与中止/急停保护机制。