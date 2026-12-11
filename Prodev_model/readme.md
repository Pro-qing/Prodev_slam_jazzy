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
