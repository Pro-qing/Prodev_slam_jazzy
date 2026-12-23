# D455 风格相机仿真

> **[English](README.md) | 简体中文 | [项目 README](../../../README.md)**

`prodev_camera` 是独立的 ROS 2 Jazzy 相机功能包，包含 Gazebo Harmonic D455 风格相机、台架场景、ROS 话题桥接和 RViz 配置。它与 `prodev_sensor` 中的 MID-360 雷达包分开构建，也不会把相机挂到机器人模型上。

该功能包用于传感器接口和标定实验，不会修改轮腿 URDF，也不会发布相机到机器人本体的安装变换。应先使用独立台架验证相机输出，再在相机接入机器人模型后加入经过标定的安装变换。

相机外壳使用 `meshes/d455_external.stl` 中转换后的公开 D455 外部网格。URDF 在光学位置增加可见的 RGB 和双红外开口，并继续使用简单碰撞包络以降低 Gazebo 碰撞开销。

## 启动

在项目 Jazzy 容器中构建并启动

```bash
cd /ros2_ws
colcon build --symlink-install --packages-select prodev_camera
source install/setup.bash
ros2 launch prodev_camera d455_demo.launch.py
```

默认启动 Gazebo 和 RViz。无窗口运行可使用 `gui:=false`。

```bash
ros2 launch prodev_camera d455_demo.launch.py gui:=false
```

如果已有 Gazebo 场景，只需要启动四路图像和 CameraInfo 的 ROS 桥接，可运行

```bash
ros2 launch prodev_camera d455_bridge.launch.py
```

台架相机独立固定在简易支架上，朝向 x 正方向。场景包含距深度光心约 2.906 m 的平面墙和近处彩色目标。

## 相机输出

RGB 为 1280×800、30 Hz，按公开规格的 90°×65° 视场设置内参。左红外、右红外和深度为 1280×720、30 Hz，按 87°×58° 设置。左右红外光心沿相机横向相距 95 mm。各消息使用独立的 ROS optical frame。

| 流 | 图像话题 | CameraInfo 话题 | 编码 | 坐标系 |
| --- | --- | --- | --- | --- |
| RGB | `/d455/color/image_raw` | `/d455/color/camera_info` | `rgb8` | `d455_color_optical_frame` |
| 左红外 | `/d455/infra1/image_rect_raw` | `/d455/infra1/camera_info` | `mono8` | `d455_infra1_optical_frame` |
| 右红外 | `/d455/infra2/image_rect_raw` | `/d455/infra2/camera_info` | `mono8` | `d455_infra2_optical_frame` |
| 深度 | `/d455/depth/image_rect_raw` | `/d455/depth/camera_info` | `32FC1`，单位 m | `d455_depth_optical_frame` |
| 灰度深度可视化 | `/d455/depth/image_mono` | — | `mono8` | `d455_depth_optical_frame` |
| 彩色深度可视化 | `/d455/depth/image_color` | — | `rgb8` | `d455_depth_optical_frame` |

`d455_link` 使用 Gazebo +X 前向坐标。相机 optical frame 遵循 REP-103，+Z 前向、+X 向右、+Y 向下。深度光心与左红外光心重合，右红外光心相对左侧沿 optical +X 相距 0.095 m。CAD 外壳外观网格绕 link Y 轴旋转 +90°，使网格局部 +Z 前面朝向 link +X。该变换只作用于外壳外观，不改变传感器位姿、光学坐标系或红外基线。

## 噪声和限制

图像来自 Gazebo 场景渲染。深度由场景几何直接生成，并通过 Gazebo 相机噪声模型加入高斯噪声，不经左右红外双目匹配。灰度和彩色深度话题均由米制 `32FC1` 深度流生成，并共用近、远距离参数。有效距离映射为可见灰阶或颜色，无效及范围外像素显示为黑色。原始 `/d455/depth/image_rect_raw` 仍保持 `32FC1`，供算法使用。可调参数如下

| 参数 | 默认值 | 说明 |
| --- | --- | --- |
| `image_noise_stddev` | `0.005` | RGB 和红外像素的归一化噪声标准差 |
| `depth_noise_stddev` | `0.01` | 深度噪声标准差，单位 m |
| `colorize_depth` | `true` | 是否启动 RGB 深度可视化节点 |
| `depth_color_near` | `0.4` | 灰度和彩色深度可视化范围近端，单位 m |
| `depth_color_far` | `10.0` | 灰度和彩色深度可视化范围远端，单位 m |

`gui` 参数同时控制 Gazebo 和 RViz。使用 `d455_demo.launch.py` 时，噪声参数会传给生成台架描述中的 Gazebo 相机传感器。

这是基于公开规格的 D455 风格模型。外壳和传感器位置为近似模型。红外图像不模拟真实红外光谱、主动投射器散斑或 D4 芯片双目匹配。深度噪声没有经过实体设备标定，不能当作实机误差模型。

## 验证

测试会启动无窗口仿真并检查图像类型和分辨率、CameraInfo、光学 frame、95 mm TF 基线、已知墙面处的几何深度、已安装的 CAD 网格以及灰度和彩色深度输出。测试还会确认有效深度像素存在变化，合成的无效深度样本映射为黑色。

```bash
colcon test --packages-select prodev_camera --ctest-args --output-on-failure
colcon test-result --verbose
```

依赖包括 `ament_cmake`、`xacro`、`robot_state_publisher`、`ros_gz_bridge`、`rviz2`、`sensor_msgs`、ROS 2 launch 和 Gazebo Harmonic。
