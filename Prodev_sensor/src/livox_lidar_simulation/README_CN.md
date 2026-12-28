# MID-360 仿真与装配

> **[English](README.md) | 简体中文 | [项目 README](../../../README.md)**

`prodev_sensor` 提供 MID-360 的 Xacro、Gazebo Harmonic 三维雷达和 ROS 2 Jazzy 点云桥接。台架使用静态场景，点云消息类型为 `sensor_msgs/msg/PointCloud2`。

## 启动台架

在 `--dev` 模式的项目容器内构建并启动。新生产镜像已经在构建时安装这个包。

```bash
cd /ros2_ws
colcon build --symlink-install --packages-select prodev_sensor
source install/setup.bash
ros2 launch prodev_sensor mid360_demo.launch.py
```

默认打开 Gazebo 和 RViz2。雷达悬挂在安装板下方，局部 +Z 朝地，+X 指向 x=3 m 的前墙。RViz 以 `stand` 为固定坐标系，从斜上方显示按台架高度着色的点云。中央蓝色轴是雷达的 +Z。倒装时点云原点离地 0.453 m，平地回波从距雷达正下方约 0.35 m 处开始，向外呈连续变化的弧线。前墙下部和右侧低靶（y=−2 m）可见。

在 RViz 的 `Displays → MID-360 points → Decay Time` 中，`0` 显示最新一帧，`0.5` 累积约五帧。在同一视角下可以看到弧线间的空隙逐渐补齐。下图在仿真时间 0.5 s 暂停时截取。

![倒装台架同一视角的 RViz 实测，左侧为第 5 帧，右侧累积第 1 至 5 帧](resources/mid360_scan_comparison.png)

关闭当前演示，再用同一个场景对比正装。安装面仍高 0.50 m，点云原点升至 0.547 m，左侧高靶（y=2 m）进入视场。

```bash
ros2 launch prodev_sensor mid360_demo.launch.py mount_orientation:=up
```

使用 `gui:=false` 可在无窗口环境运行。Gazebo 通过物理碰撞几何计算距离。`max_range` 可调节最大量程，单位为米。

```bash
ros2 launch prodev_sensor mid360_demo.launch.py gui:=false max_range:=40.0
```

## 装到机器人

在机器人的 Xacro 中引用以下组件。`parent` 是已有支架坐标系，`xyz` 和 `rpy` 是从支架到雷达底面中心的位姿，单位为米和弧度。

```xml
<xacro:include filename="$(find prodev_sensor)/urdf/mid360.xacro"/>
<xacro:livox_mid360 parent="lidar_mount" name="mid360" xyz="0 0 0" rpy="0 0 0" sim="true"/>
```

`${name}_mount` 对应安装面，`${name}_link` 对应点云原点。两者轴向一致，后者沿局部 +Z 偏移 0.047 m。`sim="false"` 用于只需要外壳与 TF 的模型。雷达质量取 0.265 kg。碰撞几何分别包络机身和朝 −X 的航插，惯量按均匀机身估算。[Livox 安装尺寸图，第 9 页](https://terra-1-g.djicdn.com/851d20f7b9f64838a34cd02351370894/Livox/Livox_Mid-360_User_Manual_EN.pdf#page=11)

传感器宏会随模型加载 `prodev_mid360_system` 插件。整车世界启用 `gz::sim::systems::Physics`，使用 Harmonic 的 DART 引擎，并在现有 `<physics>` 中加入以下碰撞检测配置。需要产生回波的物体应提供 `<collision>` 几何。

```xml
<dart><collision_detector>bullet</collision_detector></dart>
```

整车的 `robot_state_publisher` 从组合 URDF 发布 TF。仿真中用单独的入口桥接点云，`name` 与宏中的实例名一致。每个实例使用自己的 `/<name>/points` 话题和 `<name>_link` 坐标系。整车的 `/clock` 由整车启动文件桥接。

```bash
ros2 launch prodev_sensor mid360_bridge.launch.py name:=mid360
```

## CAD 与装配尺寸

FreeCAD 装配模型使用毫米，雷达底面中心与安装板接触面中心重合。展开 `MID-360` 可编辑外壳、散热筋、光学罩、压环与 M12 航插。打开 `Dimensions` 表格，修改 `PitchX` 或 `PitchY` 后重算，雷达和安装板的四个安装孔会一起移动。[可编辑的 FreeCAD 装配](cad/mid360_mount.FCStd)

机身标称 65 × 65 × 60 mm，计入航插的 X 向总长为 73 mm。底面四个 M3 螺纹孔按 48 × 36 mm 排布，CAD 用深 5 mm 的攻丝底孔表示。另有宽度 3 mm 的定位长圆槽和直径 3 mm 的定位圆孔，均深 1.8 mm。外壳参照 Livox 原版 MID-360 的 STEP 和安装图重建。仿真网格用浅灰散热壳、蓝色光学罩和深色顶盖区分部件。[Livox 模型下载](https://www.livoxtech.com/mid-360/downloads) · [安装尺寸图](https://terra-1-g.djicdn.com/851d20f7b9f64838a34cd02351370894/Livox/Livox_Mid-360_User_Manual_EN.pdf#page=21)

演示安装板为 120 × 120 × 6 mm，四个通孔直径 3.4 mm。局部几何从接触面向 −Z 延伸，悬臂从后方偏侧接入，航插后方和四个孔的工具通道留空。[雷达 STEP](cad/mid360.step) · [安装板 STEP](cad/mid360_plate.step)

Gazebo 和 RViz 共用带材质的 DAE，坐标采用米和 Z 向上。修改 CAD 时，分别选取雷达组件、安装板，从相同安装原点导出并替换对应网格。装车只需引用雷达宏。[雷达网格](meshes/mid360.dae) · [安装板网格](meshes/mid360_plate.dae)

## 点云参数与验证

Gazebo 在启动时读取 Livox 的 `scan_mode/mid360.csv`。第一列 `Time/s` 的值实际是 1 至 800,000 的连续序号。方位角从雷达局部 +X 朝 +Y 旋转，仰角取 90° 减去天顶角。每 0.1 s 依次取 20,000 行，40 帧（4 s）后从首行循环。暂停时扫描序号停止，重置世界后第一帧使用第 1–20,000 行。插件通过 Harmonic 的 `RaycastData` 将射线变换到场景，取 DART/Bullet 返回的最近碰撞。默认有效量程为 0.1–40 m。[官方扫描表](https://github.com/Livox-SDK/livox_laser_simulation/blob/main/scan_mode/mid360.csv) · [扫描表的 MIT 许可](scan_mode/LICENSE) · [Livox 技术规格](https://www.livoxtech.com/mid-360/specs)

`/mid360/points` 的类型为 `sensor_msgs/msg/PointCloud2`，`header.frame_id` 为 `mid360_link`。每帧高 1、宽 20,000，依照 CSV 行序存放四个 `float32` 字段 `x`、`y`、`z`、`intensity`。`intensity` 是命中标志，有效回波为 `1.0`，未命中或最近碰撞在盲区内时为 `0.0`。无回波位置的三个坐标均为 `NaN`，这样 RViz 会忽略无效点。当前 Gazebo Harmonic 的 RaycastData 不提供命中碰撞体的 LaserRetro 值，因此 intensity 不代表材质反射率。每帧使用同一仿真时刻的场景和传感器位姿。逐点运动畸变、材质反射率和实机噪声属于进一步的实机对照范围。

自动测试在 Jazzy 容器内分别启动倒装和正装台架。它从 ROS 收到的每个有限回波反算方向，按索引与官方表比较，要求角误差小于 0.05°，并检查暂停、重置、连续帧、整表回绕和 0.100 s 仿真帧间隔。测试用完整 TF 核对地面、前墙和标靶，验证右侧低靶遮挡后方回波，再对比单帧与五帧的地面和墙面覆盖。和某一台实机逐帧对照需要相同安装位姿、同一场景的录包。

```bash
colcon test --packages-select prodev_sensor --return-code-on-test-failure
colcon test-result --verbose
```
