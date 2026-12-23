# D455-style Camera Simulation

> **English | [简体中文](README_CN.md) | [Project README](../../../README.md)**

`prodev_camera` is a standalone ROS 2 Jazzy camera package. It contains a Gazebo Harmonic D455-style model, a test stand scene, ROS topic bridges, and an RViz configuration. It builds separately from the MID-360 package in `prodev_sensor`, and the camera is not attached to the robot model.

The package is intended for sensor-interface and calibration experiments. It does not change the wheel-leg URDF or publish a camera-to-robot mounting transform. Use the test stand to validate the camera streams first, then add a calibrated installation transform when the camera is integrated with the robot model.

The camera housing uses the converted public D455 external mesh in `meshes/d455_external.stl`. The URDF adds visible RGB and dual-infrared apertures at the optical locations and keeps a simple collision envelope for Gazebo.

## Launch

Build and start it in the project's Jazzy container

```bash
cd /ros2_ws
colcon build --symlink-install --packages-select prodev_camera
source install/setup.bash
ros2 launch prodev_camera d455_demo.launch.py
```

Gazebo and RViz start by default. Use `gui:=false` for a headless run.

```bash
ros2 launch prodev_camera d455_demo.launch.py gui:=false
```

To start only the four ROS image and CameraInfo bridges inside an existing Gazebo scene, run

```bash
ros2 launch prodev_camera d455_bridge.launch.py
```

The camera sits on a simple stand and faces the positive x direction. The scene has a plane wall about 2.906 m from the depth optical center and nearby colored targets.

## Camera streams

RGB runs at 1280×800 and 30 Hz with intrinsics based on the published 90°×65° field of view. Left IR, right IR, and depth run at 1280×720 and 30 Hz with 87°×58° intrinsics. The two infrared optical centers are 95 mm apart. Each stream uses a separate ROS optical frame.

| Stream | Image topic | CameraInfo topic | Encoding | Frame |
| --- | --- | --- | --- | --- |
| RGB | `/d455/color/image_raw` | `/d455/color/camera_info` | `rgb8` | `d455_color_optical_frame` |
| Left IR | `/d455/infra1/image_rect_raw` | `/d455/infra1/camera_info` | `mono8` | `d455_infra1_optical_frame` |
| Right IR | `/d455/infra2/image_rect_raw` | `/d455/infra2/camera_info` | `mono8` | `d455_infra2_optical_frame` |
| Depth | `/d455/depth/image_rect_raw` | `/d455/depth/camera_info` | `32FC1`, metres | `d455_depth_optical_frame` |
| Grayscale depth visualization | `/d455/depth/image_mono` | — | `mono8` | `d455_depth_optical_frame` |
| Color depth visualization | `/d455/depth/image_color` | — | `rgb8` | `d455_depth_optical_frame` |

`d455_link` follows Gazebo's +X-forward convention. Camera optical frames follow REP-103 with +Z forward, +X right, and +Y down. The depth optical center coincides with the left infrared center. The right infrared center is 0.095 m along optical +X from the left. The CAD housing visual is rotated +90° around link Y so its mesh-local +Z front faces link +X. This affects the housing appearance only. Sensor poses, optical frames, and the infrared baseline are unchanged.

## Noise and limits

Images are rendered from the Gazebo scene. Depth comes directly from scene geometry and receives Gaussian noise through the Gazebo camera noise model. It is not estimated by stereo matching. Both visualization topics are generated from the metric `32FC1` stream using the same near and far distances. Valid depths map to visible grayscale or color values. Invalid and out-of-range pixels are black. The original `/d455/depth/image_rect_raw` stream remains `32FC1` for algorithms. The launch parameters are

| Parameter | Default | Description |
| --- | --- | --- |
| `image_noise_stddev` | `0.005` | Normalized pixel noise standard deviation for RGB and IR |
| `depth_noise_stddev` | `0.01` | Depth noise standard deviation in metres |
| `colorize_depth` | `true` | Start the RGB depth visualization node |
| `depth_color_near` | `0.4` | Near end of the grayscale and color depth visualization range in metres |
| `depth_color_far` | `10.0` | Far end of the grayscale and color depth visualization range in metres |

The `gui` argument controls both Gazebo and RViz. The noise arguments are passed to the Gazebo camera sensors when `d455_demo.launch.py` generates the stand description.

This is a D455-style model based on public specifications. The housing and sensor positions are approximate. Infrared images do not simulate the real infrared spectrum, active projector speckle, or D4 stereo matching. Depth noise has not been calibrated against physical hardware and is not a device error model.

## Verification

The test starts a headless simulation and checks image types and dimensions, CameraInfo, optical frame IDs, the 95 mm TF baseline, scene-derived depth at the known wall, the installed CAD mesh, and both depth visualizations. It checks that valid depth pixels vary and invalid synthetic samples map to black.

```bash
colcon test --packages-select prodev_camera --ctest-args --output-on-failure
colcon test-result --verbose
```

Dependencies include `ament_cmake`, `xacro`, `robot_state_publisher`, `ros_gz_bridge`, `rviz2`, `sensor_msgs`, ROS 2 launch, and Gazebo Harmonic.
