# Wheel-Leg Motion Control Design

> English | [简体中文](control_design_CN.md) | [Project README](../../README.md)

**System design and phase record** · [Package README](../readme.md)

## 1. Background and Goals

P0 used `prodev_model` to provide position control for six leg joints, position and velocity feedback for eight joints, and TF updates from actual joint states. The vertical test rail permits only vertical body motion and is suitable for validating squats. After the rail is removed, the robot must also actively drive its wheels to balance.

P1 aims to maintain pitch balance on level ground and use the Qt console for low-speed forward and reverse driving, steering, and stopping. In the first version, lifting is allowed only after the robot stops. P2 will investigate changing leg length while driving and jumping.

The current code integrates velocity and steering targets, differential wheel torque, lift-after-stop behavior, body-height feedback, and an integrated GUI launch. Automated tests for the control core and UI pass. The existing approximately 34-second validation covered static balance only. Actual Gazebo responses to driving, steering, and lifting, disturbance recovery, and repeated runs remain to be validated.

## 2. System Architecture and Data Flow

### 2.1 Package Boundaries

```mermaid
flowchart TD
    UI[prodev_control_ui] -->|/cmd_vel| Control[prodev_control]
    Control -->|/odom| UI
    Control -->|left and right wheel torque| Wheels[dual-wheel effort controller]
    Legs[leg_trajectory_controller] -->|six leg joint target angles| Hardware[gz_ros2_control]
    Wheels --> Hardware
    Hardware <--> Sim[Gazebo wheel-leg model]
    Hardware --> Broadcaster[joint_state_broadcaster]
    Broadcaster -->|/joint_states| Control
    Sim --> Bridge[ros_gz_bridge]
    Bridge -->|/imu and /clock| Control
```

`prodev_model` manages the model, simulation hardware interfaces, and controller loading. The leg position controller manages the six leg joints. The dual-wheel effort controller exclusively owns the left and right wheel `effort` command interfaces. Based on feedback, `prodev_control` computes common-mode balance torque and differential steering torque, and publishes a symmetric leg trajectory when lifting is allowed. The Qt window can be started or closed independently.

### 2.2 One Control Cycle

```mermaid
flowchart LR
    Sensors[timestamped measurements] --> Check[check freshness and validity]
    Check --> Estimator[state estimation]
    Command[latest teleoperation command] --> Limit[timeout handling and limits]
    Limit --> Loop[balance and steering control]
    Estimator --> Loop
    Estimator --> Odom[odometry]
    Loop --> Output[torque allocation and protection]
    Check -->|invalid feedback| Output
    Output --> Actuator[left and right wheel commands]
```

`nodes` stores the latest measurement and command snapshots and triggers control cycles using simulation time. `estimator`, `algorithm`, and `controller` receive unit-bearing values and actual sample intervals to support offline replay. The P0 controller manager is configured for 100 Hz. A later 200 Hz trial should also record the hardware update rate, IMU sampling rate, feedback latency, and actual cycle interval. Qt key commands repeat at 20 Hz, while the balance loop should run independently.

## 3. Dynamics with a Fixed Leg Pose

### 3.1 Coordinate Frames and Model Parameters

The body frame uses +X forward, +Y left, and +Z up. Pitch angle $\theta$ is positive about +Y by the right-hand rule, so a positive value means the body leans forward. Yaw is positive about +Z, meaning a left turn. Both wheel joint axes are local +Y. Verify command and measurement directions for each wheel before the first drive.

The values below come from the default configuration in `Prodev_model/config/physical_params.yaml` and `Prodev_model/urdf/leg_module.xacro`.

| Quantity | Value | Basis |
| --- | ---: | --- |
| Body mass | 6.0 kg | `base.mass` |
| Mass excluding wheels | 10.1 kg | Body plus both hip, thigh, and shank assemblies |
| Total mass | 10.8 kg | 0.35 kg per wheel |
| Thigh and shank lengths | 0.22 m each | Default link lengths |
| Wheel radius $r$ | 0.085 m | `wheel.radius` |
| Track width $b$ | 0.40 m | $2(0.15+0.05)$ with zero hip roll |
| Initial leg pose | 0, 0.45, −0.90 rad | Each leg ordered as hip roll, hip pitch, knee pitch |

### 3.2 Static Balance Angle

With a fixed leg pose, the body and legs can be approximated as a rigid body rotating around the wheel axle. Take the midpoint between the two wheel axles as the origin. With the body level, transform each non-wheel link's inertial origin into the same frame. The center of mass is then found by mass weighting.

$$
x_c = \frac{\sum_i m_i x_i}{\sum_i m_i}, \qquad
z_c = \frac{\sum_i m_i z_i}{\sum_i m_i}
$$

The gravitational moment about +Y is approximately $\tau_g=mg(x_c\cos\theta+z_c\sin\theta)$. At rest with no other external moment, the center-of-mass projection lies over the wheel axle, giving

$$
\theta_{eq}=\operatorname{atan2}(-x_c,z_c).
$$

With the current parameters, $x_c\approx-0.0152$ m and $z_c\approx0.3611$ m, giving a theoretical balance angle of about **+2.40°**. This is a debugging starting point. Check IMU bias, pitch sign, and steady-state drift in simulation. Recalculate after changing geometry, leg pose, or mass distribution.

Wheel drive torque changes wheel-axle acceleration through wheel-ground contact and applies a reaction torque to the body. If the wheels slip, wheel speed no longer represents ground speed. The current inertia uses simplified geometry estimates and affects dynamic response. Changing leg length also changes the center of mass, equivalent rotational inertia, and wheel-axle velocity relative to the body. Gains from a fixed leg pose therefore cannot be applied directly to jumping.

## 4. State Estimation

| State | Unit | Source and checks |
| --- | --- | --- |
| Pitch and roll | rad | Convert a valid IMU quaternion into the body frame and verify the level pose and tilt direction |
| Pitch rate and yaw rate | rad/s | Transform gyro readings into the body frame. Near level, use the Y and Z components as approximations |
| Left and right wheel rates | rad/s | Look up `left_wheel_joint` and `right_wheel_joint` by name. Check array length and finite values |
| Leg joint angles | rad | Read by joint name and check that values are within the allowed fixed-pose range |
| Longitudinal wheel-axle speed | m/s | Estimate from wheel radius, both wheel rates, and body pitch rate |
| Body height | m | With both wheels in contact, estimate from leg forward kinematics, body attitude, and wheel radius |

With the axis convention above, wheel-rate readings $\dot q_L,\dot q_R$ are angular rates relative to the shanks. For a fixed leg pose, near-level body, and pure rolling on flat ground, estimate wheel-axle speed and yaw rate as follows.

$$
v \approx r\left(\frac{\dot q_L+\dot q_R}{2}+\dot\theta\right),\qquad
\omega_z \approx \frac{r}{b}(\dot q_R-\dot q_L).
$$

First validate the control loop with the ideal IMU attitude. When noise is introduced later, a complementary filter can combine gyro data and the gravity direction, reducing accelerometer weight during strong acceleration. Independently check speed and drift from Gazebo pose differences so the target speed is not mistaken for a measurement. Reassess speed and height estimates during leg motion, flight, or wheel slip.

## 5. Control Algorithms

```mermaid
flowchart LR
    Velocity[target longitudinal speed] --> PI[speed PI]
    Speed[estimated speed] --> PI
    PI -->|bounded pitch correction| PD[pitch PD]
    Trim[static balance angle] --> PD
    Pitch[pitch angle and rate] --> PD
    Yaw[target and measured yaw rate] --> Turn[steering feedback]
    PD -->|common-mode torque| Mix[left-right allocation]
    Turn -->|differential torque| Mix
    Mix --> Wheels[limited dual-wheel torque]
```

### 5.1 Cascaded Control with a Fixed Leg Pose

1. **Pitch inner loop.** Start with $\theta_{ref}=\theta_{eq}$ and compute common-mode wheel torque using $u_b=K_p(\theta-\theta_{ref})+K_d\dot\theta$. A small forward lean should make the wheels move forward to catch the center of mass. Confirm feedback direction before tuning proportional gain and damping. Record peak tilt and oscillation decay.
2. **Speed outer loop.** Set $e_v=v_{ref}-v$ and adjust the target pitch using $\theta_{ref}=\theta_{eq}+\operatorname{sat}(K_{pv}e_v+K_{iv}\int e_v\,dt)$. The outer loop should respond more slowly than the inner loop. Test zero-speed drift first, then add low-speed steps. Prevent the integral from driving farther into saturation when pitch or torque is saturated.
3. **Steering feedback.** Generate differential torque using $u_t=K_{\omega}(\omega_{ref}-\omega_z)$. First verify left and right turns in place, then test steering while driving.

Let $T$ be the allowed torque magnitude for each wheel. First limit $u_b$ to $[-T,T]$, then limit $|u_t|$ to $T-|u_b|$ so the torque needed for balance has priority. The output order is fixed as left, then right.

$$
\tau_L=u_b-u_t,\qquad \tau_R=u_b+u_t.
$$

These equations depend on the sign conventions in Section 3. All gains and limit values still need calibration. Joint limits in `joint_limits.yaml` constrain the debugging range but do not determine controller gains.

### 5.2 Comparison of Future Algorithms

| Method | Input and output | Conditions and tuning basis |
| --- | --- | --- |
| LQR | Linearize near the balance point and map state error to wheel torque with $u=-K\Delta x$ | Compare tilt, position, and control cost with a fixed leg pose. Adjust state and input weights progressively |
| VMC | Compute foot force from a virtual spring-damper and map it to joint torque with $\tau=J^T F$ | First verify the Jacobian and force directions. Leg torque control is required. Avoid contention between position and torque controllers on one joint |
| MPC | Use the current state and reference trajectory to compute an optimal finite-horizon input under constraints, then execute the first step | First assess model accuracy, constraint feasibility, and solve time, then compare tracking error |
| Reinforcement learning | A policy $a=\pi(o)$ produces actions from observations | Future simulation research only. Compare against a baseline with the same disturbances, parameter ranges, and limits |

## 6. ROS 2 Communication Interfaces

Directions are stated from the perspective of `prodev_control`. The table shows the control package's current subscriptions and publications. The jump interface is reserved by the UI only.

| Topic | Message type | Direction | Current endpoint and convention |
| --- | --- | --- | --- |
| `/cmd_vel` | `geometry_msgs/msg/Twist` | Subscribe | Use `linear.x` (m/s) and `angular.z` (rad/s). Defaults are limited to ±0.50 m/s and ±1.50 rad/s. Return to zero speed after 250 ms without an update |
| `/cmd_lift` | `std_msgs/msg/Int8` | Subscribe | `1` raises, `-1` lowers, and `0` stops adjustment. Execute only when wheel speed and drive target are both near zero |
| `/cmd_jump` | `std_msgs/msg/Empty` | Not subscribed | A standalone Qt process can send a one-shot request. The integrated wheel-leg launch disables this control |
| `/imu` | `sensor_msgs/msg/Imu` | Subscribe | Published and bridged by the Gazebo model. The node uses the orientation quaternion and body Y-axis angular velocity |
| `/joint_states` | `sensor_msgs/msg/JointState` | Subscribe | Available from P0. The node finds left and right wheel rates by joint name rather than fixed message indices |
| `/odom` | `nav_msgs/msg/Odometry` | Publish | Integrates planar position from wheel speed and uses IMU attitude. `position.z` is estimated with leg forward kinematics under a flat-ground contact assumption |
| `/wheel_effort_controller/commands` | `std_msgs/msg/Float64MultiArray` | Publish | Published by the node in left-wheel, right-wheel order, in N·m |
| `/leg_trajectory_controller/joint_trajectory` | `trajectory_msgs/msg/JointTrajectory` | Publish | Sends a symmetric six-joint trajectory only during lifting. Body-height range is 0.468–0.545 m |

Simulation time is driven by the P0 `/clock` bridge. During integration, start only the wheel-leg model so another chassis does not also own `/cmd_vel`, `/imu`, or `/odom`. Qt reads `twist.twist.linear.x` and `twist.twist.angular.z`. It displays a feedback timeout when no odometry sample arrives for more than 1 second. If speed is referenced at `base_link`, convert wheel-axle-center speed to the body origin.

## 7. Controller State Machine

```mermaid
stateDiagram-v2
    [*] --> INIT
    INIT --> WAITING : parameters and interfaces pass checks
    WAITING --> READY : feedback is continuously valid and controllers are active
    READY --> BALANCING : balance loop takes over and startup support is released
    INIT --> FAULT : invalid parameters
    WAITING --> FAULT : startup timeout
    READY --> FAULT : feedback failure
    BALANCING --> FAULT : feedback failure or fall
    FAULT --> INIT : manual reset and support restored
```

| State | Behavior after entry and exit conditions |
| --- | --- |
| `INIT` | Clear old commands and integrators, validate directions, limits, and joint names, then wait for feedback |
| `WAITING` | Keep support in place and wait for the clock, IMU, joint data, and controllers. On timeout, record the missing items |
| `READY` | Check the leg pose and startup tilt, close the loop with a zero-speed target, and release support after takeover is confirmed |
| `BALANCING` | Run the balance loop continuously. `MOVING` and `TURNING` indicate nonzero longitudinal and steering targets and can be active at the same time. Releasing keys returns to zero-speed balance |
| `FAULT` | Reject new motion requests, end the current simulation trial, record the trigger, restore support, and require a manual reset before initialization |

The current `pose_test_rail` is a fixed constraint added when generating the model. An unsupported trial needs a separately designed startup support that can be released, followed by verification that no constraint remains. `SQUATTING` and `JUMPING` are reserved for P2. Define their transition conditions after validating leg-length changes, contact detection, and landing recovery.

## 8. Safety and Fault Handling

The behavior below is intended for Gazebo simulation. Normal stopping with valid feedback must continue adjusting torque. When feedback is lost, the simulation must be able to stop the trial independently and clear stale torque.

| Scenario | Planned behavior | Check |
| --- | --- | --- |
| Key release, Space, or focus loss | Clear the old target on a zero command, decelerate using the acceleration limit, and keep balancing | Check target, measured speed, and attitude. Wheel torque is not required to be zero |
| Teleoperation disconnect | Set the target to zero after 250 ms according to a monotonic clock measured from the latest command | Interrupt the command source while driving and confirm the target returns to zero without another message |
| Clock pause or rollback | Pause integration and discard stale commands before resuming. Reinitialize after a clock rollback | Release keys while paused and confirm old commands are not replayed |
| IMU or joint fault | Block startup or enter fault during operation for missing joints, stale feedback, non-finite readings, or invalid attitude | Inject missing, stale, or invalid samples and inspect the recorded reason |
| Torque saturation or excessive wheel speed | Limit output, prevent integral buildup, and prioritize balance. Enter fault on a sustained limit violation | Record commands before and after limiting, wheel rates, and integral term |
| Severe fall or controller process exit | The current node can zero wheel torque and pause Gazebo on feedback timeout, tilt, or wheel-speed limit violations. An independent watchdog for process exit is not implemented yet | A tilt threshold has been verified to record a fault and pause the world. Process-exit protection remains to be added |

250 ms is the initial integration target. Set feedback timeouts, startup angle, maximum recoverable tilt, torque limits, and wheel-speed limits from measured timing, joint limits, and disturbance experiments. Record the basis in the corresponding experiment.

## 9. Development Roadmap

P1 fixed-pose zero-speed control code, its Chinese implementation document, and one 34-second static run are complete. Future phases still require validation as shown below. Keep the P0 rail squat as a regression test.

| Phase and goal | Prerequisites | Modules | Acceptance basis |
| --- | --- | --- | --- |
| P1.0 Engineering skeleton | Jazzy build environment | Package metadata and documentation | Complete. The control node can be built, installed, and launched |
| P1.1 Check assembly and inertia | P0 default model | `prodev_model` | Estimate the static balance angle from current mass and geometry. Model error under disturbances still needs checking |
| P1.2 Connect IMU | Defined body frame | Model, Gazebo, bridge | Connected. Attitude and angular velocity were read in a headless static simulation |
| P1.3 Drive both wheels | Reliable support and both wheels lifted | Model hardware interface and effort controller | Left and right common-mode effort interface and torque/wheel-speed protection are connected. Verify directions for the specific model |
| P1.4 Estimate state | Attitude and wheel speed available | `estimator`, `nodes` | Implemented and unit-tested. Estimated speed returned near zero in static simulation |
| P1.5 Zero-speed balance | Trusted state and controllable wheels | `controller`, `nodes` | One approximately 34-second static balance run passed. Disturbance recovery and repeated runs remain to be tested |
| P1.6 Speed and steering | Stable zero-speed balance | `controller` | Longitudinal speed PI and differential steering torque implemented. Dynamic Gazebo tracking remains to be tested |
| P1.7 Qt teleoperation | Speed loop validated | `nodes`, `prodev_control_ui` | Keys, stop, speed-command timeout, and integrated launch implemented. Full-robot behavior remains to be tested |
| P1.8 Odometry | Stable motion feedback | `estimator`, `nodes`, Qt display | Wheel-speed planar odometry and leg-FK height feedback available. Comparison against Gazebo ground truth remains to be done |
| P1.9 Lift after stopping | Fixed-pose balance available | `nodes`, model controller | Height limits, stop gating, and waiting for both legs to settle after lifting implemented. Dynamic balance remains unverified |
| P2 Variable leg length and jumping | Fixed-pose baseline, contact estimate, and leg actuation capability | Model, estimator, controller | Progressively validate variable-length balance, takeoff detection, and landing recovery |

## 10. Simulation Experiments and Acceptance Records

The first-round **design targets** are below. For each experiment, record the commit, model and parameter versions, simulation step, actual control rate, initial pose, support-release time, and recording location. Compare commands, feedback, and independent ground truth on a common simulation-time axis. Record monotonic elapsed time separately for command-disconnect tests.

| Experiment | Procedure | Design target and measurements | Measured result |
| --- | --- | --- | --- |
| Static balance | Fixed leg pose and zero-speed target, running for about 34 s in an empty world without the rail | Stay upright. During the last 10 s, pitch error relative to the balance point is under 2° and absolute longitudinal speed is under 0.05 m/s | One headless run passed. Late log values were about 0.042 rad pitch and near 0 m/s estimated speed. No disturbance was applied |
| Disturbance recovery | Apply a repeatable short forward or backward disturbance after balancing | Recover zero-speed balance. Record disturbance force, duration, peak tilt, and recovery time | Not tested |
| Speed tracking | Command 0, +0.10, 0, −0.10, and 0 m/s in sequence | Correct direction, retain balance after returning to zero, and record steady-state error, overshoot, and stopping distance | Control-logic unit tests passed. Gazebo test pending |
| Steering | Command ±0.30 rad/s in place and while driving slowly | Correct left and right turns. Record yaw-rate error and torque saturation | Control-logic unit tests passed. Gazebo test pending |
| Teleoperation disconnect | Test key release, focus loss, and abnormal exit separately | Return to zero target after a zero command or command timeout while the balance loop continues | Not tested |
| Fault protection | Interrupt feedback, simulate a fall, and exit the controller process separately | Trigger protection and record cause and action latency. Do not resume driving before reset | Not tested |

After each experiment, record pass status, anomalies, and the one parameter to change next. Store plots and screenshots under `doc/images/`, with axis units and time ranges.
