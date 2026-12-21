# Building the Wheel-Leg Model

> English | [简体中文](readme_CN.md) | [Project README](../README.md)

## Initial Structure

~~~text
Prodev_model/
├── config/                  # Joint names, limits, initial pose, inertia and dimensions (YAML)
│   ├── joint_limits.yaml
│   ├── physical_params.yaml
│   └── controllers.yaml     # Controller types, joint order, command and state interfaces
├── urdf/                    # Core reusable model (URDF / Xacro)
│   ├── common_macros.xacro  # Inertia macros for boxes and cylinders
│   ├── leg_module.xacro     # Single leg links, joints, and wheel
│   └── wheel_leg.urdf.xacro # Top-level assembly entry (parameters control symmetry, DOFs, and sensors)
├── meshes/                  # Visual and collision meshes (STL / OBJ / DAE)
│   ├── visual/
│   └── collision/
├── adapters/                # Simulator-specific exports or additions (extend as needed)
│   ├── mujoco/              # Generated or maintained MJCF (.xml) and contact/actuator settings
│   ├── gazebo/              # Gazebo simulation adapter
│   │   ├── gazebo_sim.xacro       # Wheel contact, control plugins, and optional test rail
│   │   ├── gz_spawn.launch.py     # Starts simulation, spawns the model, bridges clock, activates controllers
│   │   ├── wheel_leg_gazebo.xacro # Gazebo model entry
│   │   └── ros2_control.xacro     # Position commands for six leg joints and state interfaces for eight joints
│   └── isaac/               # Isaac Sim conversion scripts or USD/configuration notes
├── scripts/                 # Model validation, xacro expansion, conversion, and checks
│   └── check_model.py
├── prodev_model/
│   └── initial_pose.py      # Initial pose validation and spawn-height calculation
├── rviz/
│   └── demo.rviz
├── worlds/
│   └── wheel_leg_imu.sdf
└── launch/
    └── demo_launch.launch.py
~~~

## Four Principles for a Reusable Model

### Centralize Parameters with Xacro and YAML

Keep leg length, wheel diameter, track width, component mass, and joint limits in `config/*.yaml` or Xacro properties. Avoid scattering magic numbers across `.xacro` files.

Wheel-leg robots are usually symmetric left to right. Use parameters for `left` / `right` and direction (`dir`) so dimensions or masses can be changed in one place.

### Define Coordinate Frames and Joint Directions

Follow REP 103 consistently: +X forward, +Y left, and +Z up. Document each joint's rotation axis, such as pitch or roll about +Y, in comments or `joint_limits.yaml`.

The wheel rotation axis must agree with later wheel odometry and torque mapping. Otherwise, the direction can easily be reversed when the model is connected to a simulator.

### Separate Visual and Collision Geometry

Visual geometry can use detailed meshes and materials. Collision geometry should use simple primitives such as boxes, cylinders, or spheres, or a reduced convex hull.

For wheel-leg jumping and ground contact, simplified collision geometry solves faster, reduces mesh penetration and jitter, and makes behavior more consistent across physics engines.

### Start with the Minimum Movable Skeleton

The first version should include `base_link`, left and right leg links, both wheels, and the required mass and inertia. It should generate valid URDF, show the tf2 tree, and expose joint ranges. Add IMU, camera, LiDAR, and other sensor modules after basic standing, squatting, and a jump prototype work.

## Connecting to Simulators

- **Gazebo:** Reuse `urdf/wheel_leg.urdf.xacro`. Add simulation physics, controller configuration, and sensor mounts under `adapters/gazebo/`.
- **MuJoCo:** Generate or write `adapters/mujoco/*.xml` (MJCF) from the same geometry and inertia parameters. Configure `solref` / `solimp`, friction, and actuator parameters for stable jumping contact.
- **Isaac Sim:** Import or convert the URDF and meshes. Check mass, inertia, joint drive settings, and USD hierarchy names against the core model.

## View the Wheel-Leg Model in RViz 2

From the host at the repository root, start a development container with GUI support. If already inside the container, run the container commands directly.

~~~bash
bash scripts/docker_run.sh --gui --dev
~~~

On first use, or after adding a launch file, controller configuration, or RViz configuration, build the model package in the container.

~~~bash
cd /ros2_ws
source /opt/ros/jazzy/setup.bash
colcon build --symlink-install --packages-select prodev_model
~~~

Source the workspace in the same terminal and start the preview.

~~~bash
source /ros2_ws/install/setup.bash
ros2 launch prodev_model demo_launch.launch.py
~~~

The command opens **RViz 2** and **Joint State Publisher**. RViz loads `demo.rviz` and displays the model with `base_link` as its fixed frame.

To **verify the left-knee linkage**, move only the `left_knee_pitch_joint` slider. The left shank should rotate around the knee, the left wheel should move with the shank, and the body, left thigh, and right leg should remain in place. Press `Ctrl+C` in the launch terminal when finished.

## Check Initial Poses in RViz and Gazebo

Both launch files share `initial_pose` from `config/physical_params.yaml`. Left and right legs use the same joint angles, in radians. Defaults are `hip_roll=0.0`, `hip_pitch=0.45`, and `knee_pitch=-0.90`. The wheel's initial angle `wheel` is fixed at `0.0` and it is free to roll after simulation starts. Leg target angles are checked against `config/joint_limits.yaml` at startup. Use `params_file:=PATH` and `limits_file:=PATH` to select other configurations, then restart.

### RViz Preview

By default, sliders start at the configured angles. Add `use_gui:=false` to close the slider window while keeping RViz and a node that continuously publishes the configured angles. In another terminal with the workspace sourced, run `ros2 topic echo /joint_states --once` to check all eight joint angles. Close the preview before starting Gazebo to avoid two nodes publishing `/robot_description` at the same time.

## Gazebo Control and State Feedback (P0 Complete)

### Startup and Initial Pose

In a development container where the workspace is built and sourced, start Gazebo with the test rail. The rail constrains the body to move along Z only, making squat height changes easier to measure. For a headless environment, append gz_args:="-s -r empty.sdf".

~~~bash
ros2 launch prodev_model gz_spawn.launch.py pose_test_rail:=true
~~~

gz_ros2_control initializes all six leg joints directly from initial_pose. The startup script reserves 5 mm of ground clearance below the lowest point of both wheels at that pose. In the default bent-knee pose, base_link spawns at 0.506197 m and settles at about 0.501197 m above ground.

After model spawn succeeds, spawner waits for the /controller_manager service from the Gazebo plugin, then activates both controllers together according to config/controllers.yaml. Keep the simulation running and open another host terminal to enter the same container.

~~~bash
docker exec -it prodev_jazzy_container bash
~~~

Source the workspace inside the container and inspect interfaces.

~~~bash
source /opt/ros/jazzy/setup.bash
source /ros2_ws/install/setup.bash
ros2 control list_controllers --claimed-interfaces
ros2 control list_hardware_interfaces
ros2 topic info /joint_states --verbose
ros2 topic echo /joint_states --once
ros2 topic echo /clock --once
gz model -m wheel_leg_robot -p
gz topic -e -n 1 -t /world/empty/model/wheel_leg_robot/joint_state
~~~

joint_state_broadcaster and leg_trajectory_controller should both be active. The leg controller claims six position command interfaces. The left and right wheels provide state feedback only and can roll freely.

| ROS 2 topic | Purpose |
|---|---|
| /clock | clock_bridge bridges Gazebo simulation time in one direction. robot_state_publisher uses the simulation clock |
| /joint_states | Published only by joint_state_broadcaster, with position and velocity for eight joints. Controller manager update rate is 100 Hz |
| /leg_trajectory_controller/joint_trajectory | Accepts trajectory_msgs/msg/JointTrajectory with all six leg joints |
| /leg_trajectory_controller/controller_state | Compare target, measured value, and tracking error using reference.positions, feedback.positions, and error.positions |
| /tf | robot_state_publisher updates link poses from actual joint states |

In rail mode, the native Gazebo joint message also includes initial_pose_test_rail. When comparing with ROS 2, match the eight robot joints by name and simulation timestamp and read axis1.position. The rail joint is not included in /joint_states.

### Experiment Design

#### Objective

Verify that position commands for the six leg joints execute squat, hold, and return in sequence. Confirm that /joint_states, controller feedback, TF, and Gazebo's actual pose describe the same motion. The test rail constrains the body. This experiment evaluates leg trajectories and feedback only, not balance without the rail.

#### Conditions and Variables

| Item | Setting |
|---|---|
| Simulation | ROS 2 Jazzy, Gazebo Harmonic, empty.sdf world |
| Constraint | pose_test_rail:=true, body moves only along Z |
| Initial pose | Both legs use Hip Roll 0.00, Hip Pitch 0.45, and Knee Pitch -0.90 rad |
| Controllers | joint_state_broadcaster and leg_trajectory_controller are both active; manager rate is 100 Hz |
| Configuration | Default physical_params.yaml, joint_limits.yaml, and controllers.yaml |
| Independent variable | Target positions for six leg joints at 2, 4, and 6 seconds |
| Observations | Joint references, feedback and error, body height, left/right wheel TF, and native Gazebo joint state |

Keep these conditions unchanged and send one trajectory per run. Before publishing, confirm that the simulation is playing, the trajectory topic has one subscriber, and no other node is publishing trajectories.

#### Joint Targets and Timing

Joint order must exactly match leg_trajectory_controller.ros__parameters.joints in controllers.yaml. Both legs use the same targets. Wheels are passive joints and are not part of the position command. Angles below are in radians.

| Joint | Initial pose | Squat pose | Return pose | Configured limits |
|---|---:|---:|---:|---:|
| left_hip_roll_joint | 0.00 | 0.00 | 0.00 | [-0.50, 0.50] |
| left_hip_pitch_joint | 0.45 | 0.60 | 0.45 | [-1.40, 1.40] |
| left_knee_pitch_joint | -0.90 | -1.20 | -0.90 | [-2.20, 0.30] |
| right_hip_roll_joint | 0.00 | 0.00 | 0.00 | [-0.50, 0.50] |
| right_hip_pitch_joint | 0.45 | 0.60 | 0.45 | [-1.40, 1.40] |
| right_knee_pitch_joint | -0.90 | -1.20 | -0.90 | [-2.20, 0.30] |

time_from_start is simulation time elapsed from the start of the trajectory. Reach the squat target at 2 seconds, specify it again at 4 seconds to hold for two seconds, then return to the initial pose at 6 seconds. The controller interpolates between adjacent trajectory points.

| Trajectory time | Phase | Hip Roll (both) | Hip Pitch (both) | Knee Pitch (both) |
|---:|---|---:|---:|---:|
| Start | Initial pose | 0.00 | 0.45 | -0.90 |
| 2 s | Squat | 0.00 | 0.60 | -1.20 |
| 4 s | Hold squat | 0.00 | 0.60 | -1.20 |
| 6 s | Return to initial pose | 0.00 | 0.45 | -0.90 |

#### Procedure

1. In the simulation launch terminal, source ROS 2 and the workspace and start Gazebo with the rail. Rebuild the package first if its model files were changed.

   ~~~bash
   source /opt/ros/jazzy/setup.bash
   cd /ros2_ws
   colcon build --symlink-install --packages-select prodev_model
   source /ros2_ws/install/setup.bash
   ros2 launch prodev_model gz_spawn.launch.py pose_test_rail:=true
   ~~~

   Wait for the controller activation message and confirm Gazebo is playing.

2. Open another host terminal and enter the same development container.

   ~~~bash
   docker exec -it prodev_jazzy_container bash
   ~~~

   Inside the container, check controllers, command subscriber, state topic, and simulation clock.

   ~~~bash
   source /opt/ros/jazzy/setup.bash
   source /ros2_ws/install/setup.bash
   ros2 control list_controllers --claimed-interfaces
   ros2 topic info /leg_trajectory_controller/joint_trajectory
   ros2 topic info /joint_states --verbose
   ros2 topic echo /joint_states --once
   ros2 topic echo /clock --once
   ~~~

   Both controllers should be active, the trajectory topic should have one subscriber, and /joint_states should have only one publisher, joint_state_broadcaster. Its message should contain eight robot joints. Wheels should have state interfaces but should not appear among leg position command interfaces.

3. In a separate container terminal, start continuous controller feedback and Gazebo native joint-state output. In another terminal, watch the left-wheel TF. Replace left_wheel_link with right_wheel_link to check the right wheel. Run the three commands in separate terminals.

   ~~~bash
   ros2 topic echo /leg_trajectory_controller/controller_state
   ~~~

   ~~~bash
   ros2 run tf2_ros tf2_echo base_link left_wheel_link
   ~~~

   ~~~bash
   gz topic -e -t /world/empty/model/wheel_leg_robot/joint_state
   ~~~

   Before sending a trajectory, controller feedback should be close to the initial joint angles. Observe changes to reference.positions, feedback.positions, and error.positions.

4. Return to the control terminal with the workspace sourced and send one trajectory containing all six leg joints.

   ~~~bash
   ros2 topic pub --once /leg_trajectory_controller/joint_trajectory \
     trajectory_msgs/msg/JointTrajectory '
   joint_names: [left_hip_roll_joint, left_hip_pitch_joint, left_knee_pitch_joint,
                 right_hip_roll_joint, right_hip_pitch_joint, right_knee_pitch_joint]
   points:
     - positions: [0.0, 0.60, -1.20, 0.0, 0.60, -1.20]
       time_from_start: {sec: 2, nanosec: 0}
     - positions: [0.0, 0.60, -1.20, 0.0, 0.60, -1.20]
       time_from_start: {sec: 4, nanosec: 0}
     - positions: [0.0, 0.45, -0.90, 0.0, 0.45, -0.90]
       time_from_start: {sec: 6, nanosec: 0}'
   ~~~

5. Query body pose at the initial pose, during the squat hold, and after returning to the initial pose.

   ~~~bash
   gz model -m wheel_leg_robot -p
   ~~~

   Record body height before the command, from trajectory time 2 to 4 seconds, and after it stabilizes at 6 seconds. Record native joint positions and timestamps from the continuous Gazebo state message. In rail mode that message also contains initial_pose_test_rail. Compare the eight robot joints in ROS 2 and Gazebo by matching names and simulation timestamps. Press Ctrl+C in the Gazebo state terminal when done.

#### Expected Results and Acceptance

With default geometry and ignoring contact deformation, estimate body height from the following equation. r is wheel radius, z_hip is the hip-joint height offset, and L_1 and L_2 are thigh and shank lengths.

~~~text
z_base = r - z_hip + L_1 cos(q_hip) + L_2 cos(q_hip + q_knee)
~~~

Expected values with the default parameters are below. The wheel_link height is the TF Z translation of the wheel center relative to base_link.

| Phase | Body height | Relative wheel-center height |
|---|---:|---:|
| Initial pose | about 0.501197 m | about -0.416197 m |
| Squat and hold | about 0.468148 m | about -0.383148 m |
| Return pose | about 0.501197 m | about -0.416197 m |

The experiment passes if:

- All six leg joints squat, hold for two seconds, and return according to the table, with both legs moving in the same direction.
- The body lowers by about 33 mm during the squat and returns close to its initial height.
- Controller feedback returns to the initial angles and the steady-state absolute error of all six joints is below 0.01 rad.
- Left and right wheel TF update with joint motion, and ROS 2 feedback contains no rail joint.
- Both controllers remain active after the trajectory. Feedback for identically named joints in Gazebo and ROS 2 agrees when timestamps are aligned.

If controllers are inactive, the simulation clock is not advancing, feedback stops, or motion is opposite the target, do not publish the trajectory repeatedly. First check launch logs and the interfaces above. To abort, press Ctrl+C in the launch terminal and investigate.

### Acceptance Record

The following was measured with ROS 2 Jazzy, Gazebo Harmonic, default parameters, and the rail mode. Body height is Z in the Gazebo world frame. Wheel-center height is the TF translation relative to base_link.

| Phase | Body height (m) | Left/right wheel-center relative height (m) |
|---|---:|---:|
| Initial contact | 0.501196 | -0.416197 |
| Squat hold | 0.468148 | -0.383148 |
| Stable after rising | 0.501196 | -0.416197 |

- The body lowered about 33.05 mm. The squat target was held for 2.0 s, and both wheel TFs updated with the motion. Both controllers remained active after the motion.
- Peak joint tracking error during motion was about 0.0136 rad. From 6.7 to 7.1 seconds after the trajectory began, the maximum absolute error of the six joints relative to the initial target was about 0.0000094 rad, meeting the steady-state requirement of less than 0.01 rad.
- Across 727 ROS 2 and native Gazebo joint-feedback samples with matching timestamps, the maximum absolute difference in position readings for the eight joints was about 0.000724 rad.

Press Ctrl+C to stop the original launch process, then run ros2 launch prodev_model gz_spawn.launch.py to verify the default mode without a rail. This mode provides six position command interfaces, state feedback for eight joints, and TF for both wheels. Active balance control is not yet part of the model, so the body may fall over.

## Future Development Plan (Reserved)

> P1 — Mechanical assembly has geometry issues
> P1 — Inertia is still based on simplified estimates
> P2 — RViz and project configuration still need improvement

> The following items are reserved for future phases and are a planning record only. They have not been implemented on the main branch.

### 1. Refine the Model and Assets

- [ ] **Add CAD meshes and real inertia:** Export mass, center of mass, and inertia tensors from the CAD assembly to replace placeholder estimates. Improve meshes/visual/ and meshes/collision/, preferring simplified collision geometry or convex hulls.
- [ ] **Extend degrees of freedom and mechanisms:** Based on control and jumping needs, assess adding joints, such as steering/yaw, or equivalent kinematics and simulation constraints for closed-loop linkages.
- [ ] **Add sensor modules:** After basic standing, squatting, and a jump prototype work, add links and frame definitions for IMU, wheel/joint encoders, and perception sensors such as cameras and LiDAR.
- [ ] **Automate model checks:** Improve scripts/check_model.py to validate Xacro expansion, URDF validity, positive-definite inertia, and joint-limit configuration.

### 2. Multi-Simulator Adapter Layer (adapters/)

- [ ] **MuJoCo adapter:** Create the MJCF (.xml) model and actuator/contact settings under adapters/mujoco/. Focus on stable contact solving during takeoff, flight, and landing.
- [ ] Add **Gazebo sensor plugins** under adapters/gazebo/ and verify new ROS 2 topics and tf2 transforms.
- [ ] **Isaac Sim adapter:** Document model conversion/import and USD hierarchy conventions under adapters/isaac/. Check consistency of mass, inertia, and drive parameters.

### 3. Wheel-Leg Jump Control and Communication Interfaces

- [ ] **Jump command and status messages:** Define formal jump-control and status-feedback interfaces after the architecture settles, with fields such as jump_id, jump_type, jump_height, body_height, jump_state, and is_airborne.
- [ ] **Coordinate jump stages with state estimation:** Complete takeoff, flight, and landing-cushion transitions, and handle wheel odometry and attitude estimation appropriately during flight and contact.
- [ ] **Safety limits and fault protection:** Add height, angle, and torque limits and abort/emergency-stop protection in the control layer.
