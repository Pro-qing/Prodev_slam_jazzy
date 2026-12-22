# Changelog

> **English** | [简体中文](CHANGELOG_CN.md) | [Project README](README.md)

All notable changes to this project will be documented in this file.

## [0.1.1-pre] - 2026-12-17

### Added
- Switch the primary bringup and Docker workspace to the wheel-leg model. Remove the legacy differential-drive `Prodev_simulation` package and obsolete integrated SLAM launch, while retaining Cartographer components for future wheel-leg integration.
- Add English and Simplified Chinese versions of the project documentation and link common sections from the root README.
- Add a Gazebo IMU sensor to `base_link` at 100 Hz, publish `sensor_msgs/msg/Imu` on `/imu` through `ros_gz_bridge` with ROS frame ID `base_link`, and provide `wheel_leg_imu.sdf` for IMU simulation.
- Add forward speed and yaw-rate control with command timeouts, wheel odometry, and configurable drive limits to `prodev_control`.
- Add symmetric leg kinematics and stopped-only body-height adjustment, with height reported through `/odom` and shown in the Qt console.
- Add an integrated Gazebo, controller, and teleoperation launch, with an option to disable the unimplemented jump control.
- Add the independent `prodev_camera` package with a D455-style Gazebo Harmonic test stand, RGB, infrared, depth, CameraInfo, optical TF, and geometry-derived depth noise.
- Add the public D455 external mesh to the camera package and publish an RGB colorized depth visualization on `/d455/depth/image_color` while retaining metric `32FC1` depth.

### Changed
- Expand the `prodev_model` README with the control experiment design, operating procedure, observation metrics, expected results, and acceptance criteria.
- Verify positive and negative effort commands for both Gazebo wheel joints. Confirm the corresponding position and velocity responses, with wheel velocity returning to approximately zero after a zero-effort command.
- Update control, bringup, and console documentation. Extend the controller and Qt tests for driving, turning, and body-height feedback.
- Record residual rolling observed during height changes and the remaining simulation validation gaps.
- Update the bilingual project guides, camera package README, release checks, and pull request template to document the standalone camera workflow.

## [0.1.0] - 2026-12-16

### Added
- Enhanced `prodev_control_ui` with body height control, keyboard-based speed adjustment, and standalone ROS 2 launch support.
- Added the `/cmd_lift` topic to support simultaneous driving and body height adjustment.
- Add independent project and ROS package version checks, a Docker release test suite and automatic tagging and publication after a verified release PR merges.
- Add the initial `prodev_control` package skeleton and motion-control design documentation.
- Reserve module directories for state estimation, control algorithms, controllers, ROS 2 nodes, configuration, launch files, and tests without adding runtime control code.
- Add a parameterized URDF/Xacro model of a two-wheeled legged robot in `prodev_model`.
- Add RViz2 visualization and Gazebo Sim support for the wheeled-legged robot.
- Integrate `ros2_control` and `gz_ros2_control` for simulated joint control and state feedback.
- Implement position control for six leg joints and position and velocity feedback for all eight joints.
- Support initial pose stabilization and squat-and-stand motions using a vertical test rail.
- Improve simulation clock synchronization, dynamic TF publishing, and Docker development environment support.
- Add the reusable `prodev_sensor` MID-360 model, point cloud bridge and standalone Gazebo/RViz test stand.
- Add the `prodev_control_ui` Qt console for keyboard (`WASD`) and mouse driving. Operators can adjust target speeds and monitor measured linear and angular velocity from `/odom`. Pressing Space or switching away from the window immediately sends a zero-velocity command.
- Add a Jump button and `J` shortcut. Each press publishes one `std_msgs/msg/Empty` request on `/cmd_jump`, including while driving. Holding the input does not repeat the request.
- Include the console in the Docker image and mount its source in `--dev` mode. Launch it inside the container with `ros2 run prodev_control_ui teleop_ui`.

## [0.0.3] - 2026-07-05

### Added
- Add `Prodev_slam` SLAM package with Cartographer 2D mapping algorithm integration.
- Add `cartographer.launch.py` launch file with automatic Cartographer node and rviz2 visualization.
- Add `slam_sim.launch.py` integrated simulation + SLAM launch file.
- Add `cartographer_2d.lua` Cartographer 2D mapping parameter configuration.
- Add `rviz/cartographer.rviz` SLAM visualization configuration (Map, LaserScan, RobotModel, TF).
- Add `Prodev_slam/maps/map.pbstream` saved Cartographer map file.
- Add rear caster wheel to robot model for improved stability.
- Add complete SLAM mapping workflow documentation (keyboard control, map saving) to README.
- Add robot model description and sensor configuration to README.
- Add NVIDIA Container Toolkit prerequisite documentation to README.
- Add `--no-cache` independent option to `docker_run.sh` for rebuilding without Docker cache.
- Use binary `ros-jazzy-cartographer-ros` and `ros-jazzy-cartographer-rviz` packages instead of building from source.
- Update `Prodev_slam/CMakeLists.txt` install rules to include `maps` directory.

### Changed
- Update README map saving section to use Cartographer services instead of nav2_map_server.
- Configure DiffDrive plugin `odom_frame_id` and `child_frame_id` to remove Gazebo `robot/` prefix issue.
- Restore ros_gz_bridge TF bridge (`/tf@tf2_msgs/msg/TFMessage[gz.msgs.Pose_V`).
- Restore Cartographer config `provide_odom_frame = false` and `published_frame = "odom"`.
- Update `cartographer.launch.py` to auto-start rviz2 visualization.
- Update Dockerfile with Cartographer dependencies.
- Unify all package versions to `0.0.3`.

### Fixed
- Fix DiffDrive plugin missing TF bridge: add `<tf_topic>/tf</tf_topic>` to publish `odom → base_link` TF to ROS.
- Fix IMU frame offset: change `imu_joint` origin to `xyz="0 0 0"` to colocate IMU frame with `base_link`.
- Fix rviz Map display QoS Durability Policy from Volatile to Transient Local, resolving map not displaying.
- Fix rviz config missing Interact tool and RobotModel display.
- Fix `rviz/cartographer.rviz` Panel class names to use correct ROS2 Jazzy classes.
- Fix robot drive wheel axis direction to correct forward movement.

## [0.0.2] - 2026-06-30

### Added
- Add production `Dockerfile` at repository root for building standalone Docker image.
- Add `scripts/docker_run.sh` with options: `--build`, `--gui`, `--dev`, `--mirror`, `--wsl`.
- Support optional USTC apt mirror via `--build-arg MIRROR=ustc` for faster builds in China.
- Add VS Code Dev Container configuration (`.devcontainer/`).
- Add `Prodev_bringup` package as top-level system bringup entry.
- Add `slam_maze.world` Gazebo world for SLAM simulation.
- Support selecting Gazebo world file via `world` launch argument.
- Add `sensor_tf.launch.py` for static sensor calibration TF publishers.
- Add GitHub issue and pull request templates.
- Add `CONTRIBUTING.md` contribution guidelines.
- Add `LICENSE` under GNU General Public License v3.0 (GPL-3.0).
- Expand `slam_maze.world` with new outer boundary and internal elements.
- Add internal zig-zag partition walls to extended maze region.

### Changed
- Restructure project layout.
- Update `Prodev_simulation` package with proper `package.xml` and `CMakeLists.txt`.
- Update `gazebo_sim.launch.py` to use `Prodev_simulation` and `Prodev_bringup` packages.
- Update README with Docker build/run instructions, mirror selection, and WSL2 notes.
- Update `.gitignore` with common ROS2/IDE/OS exclusions.
- Refactor `Prodev_simulation` package to be self-contained.

### Fixed
- Fix `gz sim` launch command by removing invalid `-f` option.
- Fix `Prodev_bringup` package by removing references to non-existent config/rviz directories.
- Adjust robot initial spawn position to avoid wall collision in `slam_maze.world`.
- Adjust poses and dimensions for new inner walls in extended maze region.

## [0.0.1] - 2026-06-25

### Added
- Initial project structure.
- Basic `Prodev_simulation` package with URDF, launch file, and empty Gazebo world.
- Project documentation (README, docs).
