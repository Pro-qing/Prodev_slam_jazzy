# MID-360 Simulation and Assembly

> **English | [简体中文](README_CN.md) | [Project README](../../../README.md)**

`prodev_sensor` provides the MID-360 Xacro, a Gazebo Harmonic 3D lidar, and a ROS 2 Jazzy point-cloud bridge. The test stand uses a static scene and publishes `sensor_msgs/msg/PointCloud2`.

## Launch the Test Stand

Build and launch inside the project container started in `--dev` mode. New production images install this package during the image build.

~~~bash
cd /ros2_ws
colcon build --symlink-install --packages-select prodev_sensor
source install/setup.bash
ros2 launch prodev_sensor mid360_demo.launch.py
~~~

Gazebo and RViz2 open by default. The lidar hangs below the mounting plate, with local +Z pointing down and +X facing the front wall at x=3 m. RViz uses `stand` as its fixed frame and shows the point cloud colored by stand height from an oblique overhead view. The central blue axis is the lidar's +Z axis. In the inverted mount, the point-cloud origin is 0.453 m above the floor. Returns from the flat floor begin about 0.35 m directly below the lidar and form a continuous arc outward. The lower part of the front wall and the low target on the right (y=−2 m) are visible.

In RViz, set `Displays → MID-360 points → Decay Time` to `0` to show the latest frame, or `0.5` to accumulate about five frames. From the same view, gaps between arcs gradually fill in. The image below was captured while simulation time was paused at 0.5 s.

![RViz measurement from the same view of the inverted test stand, frame 5 on the left and accumulated frames 1 through 5 on the right](resources/mid360_scan_comparison.png)

Close the current demo, then compare the upright mount in the same scene. The mounting surface remains 0.50 m high, and the point-cloud origin rises to 0.547 m. The high target on the left (y=2 m) enters the field of view.

~~~bash
ros2 launch prodev_sensor mid360_demo.launch.py mount_orientation:=up
~~~

Use `gui:=false` to run without windows. Gazebo calculates distances using physical collision geometry. The `max_range` parameter sets the maximum range in meters.

~~~bash
ros2 launch prodev_sensor mid360_demo.launch.py gui:=false max_range:=40.0
~~~

## Mount on the Robot

Include the following component in the robot Xacro. `parent` is the existing mount frame. `xyz` and `rpy` are the pose from the mount to the center of the lidar base, in meters and radians.

~~~xml
<xacro:include filename="$(find prodev_sensor)/urdf/mid360.xacro"/>
<xacro:livox_mid360 parent="lidar_mount" name="mid360" xyz="0 0 0" rpy="0 0 0" sim="true"/>
~~~

${name}_mount corresponds to the mounting surface, and ${name}_link to the point-cloud origin. Both use the same axes. The latter is offset by 0.047 m along local +Z. Set `sim="false"` when only the enclosure and TF are needed. The lidar mass is 0.265 kg. Collision geometry separately encloses the body and the connector facing −X. Inertia is estimated from a uniform body. See the [Livox installation drawing, page 9](https://terra-1-g.djicdn.com/851d20f7b9f64838a34cd02351370894/Livox/Livox_Mid-360_User_Manual_EN.pdf#page=11).

The sensor macro loads the `prodev_mid360_system` plugin with the model. The full-robot world enables `gz::sim::systems::Physics` and uses Harmonic's DART engine. Add the following collision-detection setting to the existing `<physics>` element. Objects that should produce returns need `<collision>` geometry.

~~~xml
<dart><collision_detector>bullet</collision_detector></dart>
~~~

The full robot's `robot_state_publisher` publishes TF from the combined URDF. In simulation, use a separate entry point to bridge the point cloud, with `name` matching the macro instance name. Each instance uses its own `/<name>/points` topic and `<name>_link` frame. The full-robot launch file bridges `/clock`.

~~~bash
ros2 launch prodev_sensor mid360_bridge.launch.py name:=mid360
~~~

## CAD and Assembly Dimensions

The FreeCAD assembly uses millimeters. The center of the lidar base coincides with the center of the mounting-plate contact surface. Expand `MID-360` to edit the enclosure, cooling fins, optical cover, retaining ring, and M12 connector. In the `Dimensions` spreadsheet, change `PitchX` or `PitchY` and recompute to move all four mounting holes on the lidar and plate together. [Editable FreeCAD assembly](cad/mid360_mount.FCStd)

The nominal body size is 65 × 65 × 60 mm. The total X length including the connector is 73 mm. Four M3 threaded holes on the bottom are arranged on a 48 × 36 mm pattern. The CAD represents them as tapped pilot holes 5 mm deep. It also has a 3 mm wide locating slot and a 3 mm diameter locating hole, both 1.8 mm deep. The enclosure was rebuilt from the original Livox STEP model and installation drawing. Gazebo meshes distinguish the parts with a light-gray heat sink, blue optical cover, and dark top cover. [Livox model download](https://www.livoxtech.com/mid-360/downloads) · [Installation drawing](https://terra-1-g.djicdn.com/851d20f7b9f64838a34cd02351370894/Livox/Livox_Mid-360_User_Manual_EN.pdf#page=21)

The demo mounting plate is 120 × 120 × 6 mm, with four 3.4 mm through-holes. Local geometry extends from the contact surface toward −Z. A cantilever arm attaches from the rear side, leaving tool access behind the connector and around all four holes. [Lidar STEP](cad/mid360.step) · [Mounting-plate STEP](cad/mid360_plate.step)

Gazebo and RViz share textured DAE meshes, using meters and Z-up coordinates. When changing the CAD, select the lidar assembly and mounting plate separately, export them from the same assembly origin, and replace the corresponding meshes. Installing the lidar only requires including the lidar macro. [Lidar mesh](meshes/mid360.dae) · [Mounting-plate mesh](meshes/mid360_plate.dae)

## Point-Cloud Parameters and Validation

At startup, Gazebo reads Livox's `scan_mode/mid360.csv`. The first column, `Time/s`, is actually a continuous sequence from 1 to 800,000. Azimuth rotates from local +X toward +Y. Elevation is 90° minus the zenith angle. The plugin takes 20,000 rows every 0.1 s and loops back to the first row after 40 frames (4 s). The sequence stops while paused. After resetting the world, the first frame uses rows 1–20,000. The plugin transforms rays into the scene through Harmonic's `RaycastData` and uses the nearest collision returned by DART/Bullet. The default valid range is 0.1–40 m. [Official scan table](https://github.com/Livox-SDK/livox_laser_simulation/blob/main/scan_mode/mid360.csv) · [MIT license for the scan table](scan_mode/LICENSE) · [Livox specifications](https://www.livoxtech.com/mid-360/specs)

`/mid360/points` is a `sensor_msgs/msg/PointCloud2` message with `header.frame_id` set to `mid360_link`. Each frame has a height of 1 and width of 20,000, with three `float32` fields, `x`, `y`, and `z`, stored in CSV row order. For a missed return or a nearest collision inside the blind zone, all three coordinates at that position are `NaN`. Every frame uses the scene and sensor pose at one simulation time. Per-point motion distortion, material reflectance, and real-device noise remain for future comparison with hardware.

Automated tests launch both inverted and upright test stands in a Jazzy container. For every finite return received from ROS, they reconstruct its direction and compare it by index with the official table, requiring angular error below 0.05°. They also check pause, reset, consecutive frames, full-table wraparound, and a 0.100 s simulation-frame interval. Tests use the full TF tree to check the floor, front wall, and targets, verify that the low target on the right occludes returns behind it, and compare floor and wall coverage across one and five frames. Frame-by-frame comparison with a specific physical unit requires a bag recorded in the same scene and mounting pose.

~~~bash
colcon test --packages-select prodev_sensor --return-code-on-test-failure
colcon test-result --verbose
~~~
