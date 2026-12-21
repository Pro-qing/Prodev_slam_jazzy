# Wheel-Leg Balance and Motion Control Implementation

> English | [简体中文](balancer_implementation_CN.md) | [Project README](../../README.md)

This document describes the implementation structure, key design choices, startup procedure, and simulation tuning steps for balance, driving, and lift-after-stop control in `prodev_control`. Static balance was separately verified in Gazebo's `empty` world. A later empty-world smoke test showed driving, steering, and height feedback, but lifting to maximum height produced clearly elevated wheel speed and residual rolling. This does not count as validation of dynamic balance during leg-length changes.

The initial gains once ran continuously for about 34 seconds in a headless static simulation. Pitch converged near the estimated balance angle and estimated forward speed approached zero. Later short driving and steering tests showed responses. During lifting, estimated speed reached about 0.87 m/s, and residual rolling remained after release. Disturbance recovery, different starting poses, and speed-loop behavior with changing leg length have not been validated.

## Operating Scope

- The balancer controls common-mode torque on the left and right wheels. A speed PI loop tracks forward speed, and differential wheel torque controls yaw rate.
- The default `/cmd_vel` limits are ±0.50 m/s and ±1.50 rad/s. If no command arrives for 250 ms, the target returns to zero.
- Q/E adjust the target height through `/cmd_lift`, within 0.468–0.545 m. The controller changes leg length only when the drive target is zero and the wheels have stopped. After a key is released, driving resumes after both legs have settled.
- `/odom` uses wheel speed to estimate planar speed and position, and uses forward kinematics of both legs to estimate height. The height estimate assumes symmetric legs and wheel contact on flat ground.
- Jump control is not implemented. The standalone UI keeps a jump request, while the integrated wheel-leg launch disables that control.
- `balance_empty.launch.py` keeps Gazebo in server-only mode without a GUI. The integrated GUI, control, and UI launch entry is `Prodev_bringup/wheel_leg_control.launch.py`.

## Files and Responsibilities

| File | Responsibility |
| --- | --- |
| `include/prodev_control/common/balance_types.hpp` | Carries unit-bearing state and left/right wheel torques between the estimator and controller |
| `src/estimator/state_estimator.cpp` | Normalizes the IMU quaternion and estimates pitch, yaw, and longitudinal/lateral wheel speeds |
| `src/controller/balance_controller.cpp` | Computes the pitch reference from speed error, common-mode torque from pitch PD, and differential torque from yaw-rate error |
| `src/kinematics/leg_kinematics.cpp` | Converts body height and symmetric leg pose using forward and inverse kinematics under an equal-length, two-link assumption |
| `src/nodes/balance_controller_node.cpp` | Manages sensor and command timeouts, stop gating, leg trajectories, odometry, Gazebo start/pause, and fault protection |
| `config/balance.yaml` | Sets model geometry, balance and steering gains, speed and height limits, interface names, and fault thresholds |
| `launch/balance_empty.launch.py` | Starts the empty world, model, Gazebo service bridge, and balancer without a GUI |
| `test/balance_core_test.cpp` | Checks estimator and controller mathematics independently of ROS |

## State Estimation and Control Computation

The model uses +X forward, +Y left, and +Z up. IMU pitch is computed about the Y axis, using `angular_velocity.y` for angular rate. The estimator normalizes the quaternion first, then computes

```text
pitch = asin(clamp(2 * (w*y - z*x), -1, 1))
```

Wheel rates are matched by name in the `name` and `velocity` arrays from `/joint_states`, using `left_wheel_joint` and `right_wheel_joint`. Array order is not assumed.

With a fixed leg pose and pure rolling of both wheels, the current model estimates forward speed as

```text
speed = wheel_radius * ((left_rate + right_rate) / 2 + pitch_rate)
```

The forward-speed estimate uses the original calculation

```text
forward_speed = wheel_radius * ((left_rate + right_rate) / 2 + pitch_rate)
```

Yaw rate is estimated from differential wheel speed

```text
yaw_rate = wheel_radius * (right_rate - left_rate) / wheel_track_width
```

Speed estimates are unreliable during wheel slip, flight, or leg motion. The speed PI is paused while lifting, while the pitch balance loop remains active.

The controller computes speed error as `target_speed - measured_speed` and uses the PI integral term to produce a bounded pitch correction. The final pitch reference is the static balance angle plus this correction. The inner loop computes

```text
wheel_torque = pitch_kp * (pitch - pitch_reference)
             + pitch_kd * pitch_rate
```

The pitch loop produces common-mode torque for both wheels. The yaw-rate loop mixes differential torque into the outputs. Each wheel torque is limited independently. The speed integral is frozen when torque or pitch correction is saturated and the integral would drive farther into saturation. `pitch_trim_height_gain_rad_per_m` is an adjustable height compensation with a default of zero. Calibrate it in simulation.

The model document estimates a static balance angle of about `+0.0419 rad` for the default leg pose. This starting value is derived from current geometry and mass and must be checked in static simulation. Set `wheel_effort_sign` to `1` or `-1` to correct the model joint torque sign.

## Startup Sequence and Fault Actions

Gazebo initially starts with `gz sim -s empty_with_imu.sdf`. This world contains only the ground, light, physics, IMU, and basic Gazebo systems. The `-s` option runs server-only, and without `-r` the world starts paused. The launch file starts controller loading and the control node and bridges the `/world/empty/control` service.

The control node uses a wall-clock timer to wait for the IMU, joint states, wheel-effort-controller subscriber, and world-control service. Switching ros2_control controllers requires Gazebo to advance simulation steps, so the controllers become active only after the world is unpaused. No new sensor measurements arrive before the ROS simulation clock starts. The controller outputs torque only after receiving its first valid IMU and joint-feedback set.

After balancing begins, the control cycle is driven by ROS simulation time. A separate wall-clock monitor checks feedback freshness and can run even while simulation time is stopped. On an IMU or joint-feedback timeout, invalid attitude, tilt reaching the fault threshold, or wheel speed reaching its protection limit, the node publishes zero wheel torque, records the reason, and requests that the world pause. The wheel-speed fault threshold is below the model's configured 30 rad/s speed limit. A fault requires manual inspection and restart. The node does not reset automatically.

## Build, Test, and Run

Run these commands in the Jazzy development container. `scripts/docker_run.sh --dev` mounts this package at `/ros2_ws/src/Prodev_control`.

```bash
source /opt/ros/jazzy/setup.bash
cd /ros2_ws
colcon build --packages-up-to prodev_control --symlink-install
source install/setup.bash
colcon test --packages-select prodev_control --event-handlers console_direct+
colcon test-result --verbose
```

Start the simulation with:

```bash
ros2 launch prodev_control balance_empty.launch.py
```

This launch always uses Gazebo server-only mode without a GUI and does not start RViz or a Qt window. Node and Gazebo logs appear in the current terminal. During startup, check topics from another terminal:

```bash
ros2 topic echo --once /imu
ros2 topic echo --once /joint_states
ros2 topic info /wheel_effort_controller/commands
ros2 service list | grep /world/empty/control
```

## Tuning Procedure

Change one parameter at a time. Record a copy of the configuration, peak tilt, steady-state drift, maximum wheel torque, and whether a fault occurred. Copy the parameter file before editing:

```bash
cp /ros2_ws/src/Prodev_control/config/balance.yaml /tmp/balance_tuning.yaml
```

If the package is at a different path in the workspace, use `ros2 pkg prefix --share prodev_control` to locate the installed share directory and copy its `config/balance.yaml`. Pass the tuning copy through a launch argument:

```bash
ros2 launch prodev_control balance_empty.launch.py balance_params:=/tmp/balance_tuning.yaml
```

Tune in this order:

1. **Check directions.** Compare the IMU and model state to verify zero and positive/negative tilt. Set speed gains to zero and start with small `pitch_kp` and `pitch_kd`. For a slight forward lean, check whether both wheel commands tend to restore the angle. If the sign is reversed, first check IMU orientation, then try changing `wheel_effort_sign` from `1` to `-1`.
2. **Tune pitch proportional gain.** Increase `pitch_kp` gradually until a small tilt is corrected promptly. If oscillation is pronounced, lower proportional gain or increase `pitch_kd`.
3. **Tune pitch damping.** Increase `pitch_kd` gradually and observe whether oscillation decays faster. If response slows and torque noise is obvious, reduce damping somewhat.
4. **Check the balance angle.** During a short test without saturation, observe the steady pitch angle. If it has a persistent offset, adjust `pitch_trim_rad` gradually and check IMU bias.
5. **Add speed PI.** Start with a small `speed_kp` to reduce longitudinal drift without slow oscillation, then gradually add `speed_ki` to remove steady-state drift. Keep `max_pitch_offset_rad` small to avoid asking the speed loop for excessive tilt.
6. **Verify safety limits.** Confirm that the absolute command never exceeds `max_wheel_torque_nm`. For feedback timeout, tilt reaching `tilt_fault_rad`, or wheel speed reaching `max_wheel_speed_rad_s`, verify that the terminal records a fault and pauses simulation. Do not hide incorrect direction or unstable gains by loosening protection limits.
7. **Record a 30-second trial.** After confirming parameters, run for at least 30 seconds from a stationary initial state. Record pitch, wheel speed, estimated speed, both wheel torques, and Gazebo simulation time. Record a stable pass only after actual curves meet project acceptance targets.

The first-round values `pitch_kp=15`, `pitch_kd=2`, `speed_kp=0.15`, and `speed_ki=0.02` are simulation starting points, not completed disturbance tuning. Model inertia, contact friction, IMU mounting direction, and torque sign all affect results. If the node pauses on a timeout or tilt fault, inspect the terminal fault text before tuning. Do not make it restart automatically.
