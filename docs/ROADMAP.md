# Wheel-Leg Robot Development Roadmap

> **English** | [简体中文](ROADMAP_CN.md) | [Project README](../README.md)

This roadmap records the development direction of the ROS 2 Jazzy workspace. The project is built around the wheel-leg model and its simulation interfaces. SLAM and navigation depend on validated wheel-leg sensors, odometry, and TF behavior.

## Current Status on `main`

- The Gazebo wheel-leg model provides six leg position interfaces, wheel torque control, joint feedback, and an IMU bridge.
- `Prodev_bringup` provides an integrated wheel-leg control launch and supports the model package's test-rail experiment.
- `prodev_control` provides balancing, driving, stopped-only lifting, state estimation, wheel-leg odometry, and fault protection.
- The Qt teleoperation console is connected to the integrated wheel-leg launch. Jump and landing control are not implemented.
- MID-360 currently runs on a standalone test stand. On-robot mounting and SLAM sensor integration are still pending.
- The standalone D455-style camera stand provides RGB, infrared, depth, CameraInfo, and optical TF streams from Gazebo geometry. Mounting the camera on the wheel-leg model and calibrating camera-to-base extrinsics remain future integration work.
- Short static balancing and driving checks are recorded. Higher estimated wheel speed and residual rolling were observed during lifting. Disturbance recovery, repeatability, and full GUI validation remain incomplete.

## Development Stages

### 1. Validate the Model and Simulation Interfaces

- Check the initial pose, joint directions, torque command order, IMU coordinate frame, and sensor timestamps.
- Record model geometry, inertia, controller configuration, and Gazebo parameters used in experiments.
- Keep the vertical test rail as a repeatable setup for leg trajectories and state feedback.

**Acceptance** — The model starts reliably, expected controllers become active, joint feedback matches Gazebo state, and left and right wheel torque directions are confirmed separately.

### 2. Validate Balancing, Driving, and Stopped-Only Lifting

- Repeat fixed-leg-pose zero-speed balancing, low-speed forward and reverse driving, and turning experiments.
- Verify stopped-only lifting, body-height feedback, command timeouts, and fault protection.
- Record repeatability, disturbance response, GUI behavior, and fault recovery.

**Acceptance** — Fixed-pose balancing, forward and reverse driving, turning, stopping, and lift gating pass repeatable Gazebo experiments. Record duration, tracking error, faults, and known limitations.

### 3. Improve Variable-Leg-Length Motion

- Analyze wheel speed and balance drift during lifting.
- Add height-dependent balance compensation and test across the configured height range.
- Repeat experiments under disturbances, from different initial poses, and after controller restarts.

**Acceptance** — Lifting does not cause uncontrolled rolling, and the robot can recover zero-speed balance after a height change.

### 4. Develop Jump and Landing Control

- Define takeoff and touchdown observations, leg trajectories, and wheel control between the airborne and landing phases.
- Start with low-energy, repeatable simulated jumps and add recovery behavior for abnormal landings.

**Acceptance** — Multiple takeoff and landing trials complete without manual intervention. Record touchdown state, body pose, and wheel state.

### 5. Integrate Perception, SLAM, and Navigation

- Mount the LiDAR on the wheel-leg model and calibrate its extrinsics.
- Mount the camera on the wheel-leg model, calibrate camera-to-base extrinsics, and preserve the standalone camera stand for repeatable stream checks.
- Validate `/scan`, `/imu`, the camera RGB, infrared, depth and CameraInfo topics, wheel-leg `/odom`, and the `map → odom → base_link` TF chain together.
- Integrate Cartographer after the sensor and odometry interfaces are stable, then evaluate Nav2 using saved maps.

**Acceptance** — Mapping and localization on the wheel-leg platform run repeatably, with coordinate-frame conventions, camera calibration results, sensor rates, and camera stream formats recorded. Test Nav2 with validated maps and wheel-leg motion feedback.

### 6. Prepare for Physical Robot Deployment

- Keep the simulation model and control interfaces consistent with the physical robot.
- Define hardware startup, calibration, emergency-stop, and diagnostics procedures.

**Acceptance** — The physical and simulated robots have documented interfaces, and controlled experiments validate the assumptions that are expected to carry over from simulation.

## Cross-Stage Work

- Add automated unit and startup checks as controllers and interfaces change.
- Associate experiment records with source commits and parameter files.
- Update the project introduction and package guides when behavior changes.
- Keep historical release notes as records of earlier project versions.
