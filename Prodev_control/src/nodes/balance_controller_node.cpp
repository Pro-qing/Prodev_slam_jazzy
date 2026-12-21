#include "prodev_control/controller/balance_controller.hpp"
#include "prodev_control/estimator/state_estimator.hpp"
#include "prodev_control/kinematics/leg_kinematics.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <functional>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>

#include "rclcpp/rclcpp.hpp"
#include "geometry_msgs/msg/twist.hpp"
#include "nav_msgs/msg/odometry.hpp"
#include "ros_gz_interfaces/srv/control_world.hpp"
#include "sensor_msgs/msg/imu.hpp"
#include "sensor_msgs/msg/joint_state.hpp"
#include "std_msgs/msg/float64_multi_array.hpp"
#include "std_msgs/msg/int8.hpp"
#include "trajectory_msgs/msg/joint_trajectory.hpp"
#include "trajectory_msgs/msg/joint_trajectory_point.hpp"

namespace prodev_control
{
namespace
{

using SteadyClock = std::chrono::steady_clock;

enum class RunState
{
  kWaitingForInterfaces,
  kUnpausePending,
  kWaitingForFeedback,
  kBalancing,
  kFault
};

BalanceControllerConfig read_controller_config(rclcpp::Node & node)
{
  BalanceControllerConfig config;
  config.pitch_trim_rad = node.declare_parameter<double>("pitch_trim_rad", 0.0419);
  config.target_speed_m_s = node.declare_parameter<double>("target_speed_m_s", 0.0);
  config.pitch_kp = node.declare_parameter<double>("pitch_kp", 15.0);
  config.pitch_kd = node.declare_parameter<double>("pitch_kd", 2.0);
  config.speed_kp = node.declare_parameter<double>("speed_kp", 0.15);
  config.speed_ki = node.declare_parameter<double>("speed_ki", 0.02);
  config.max_pitch_offset_rad = node.declare_parameter<double>("max_pitch_offset_rad", 0.12);
  config.max_wheel_torque_nm = node.declare_parameter<double>("max_wheel_torque_nm", 25.0);
  config.max_speed_integral_m = node.declare_parameter<double>("max_speed_integral_m", 0.5);
  config.yaw_rate_kp = node.declare_parameter<double>("yaw_rate_kp", 4.0);
  config.max_yaw_torque_nm = node.declare_parameter<double>("max_yaw_torque_nm", 4.0);
  config.pitch_trim_height_gain_rad_per_m = node.declare_parameter<double>(
    "pitch_trim_height_gain_rad_per_m", 0.0);
  config.reference_height_m = node.declare_parameter<double>("reference_height_m", 0.501);
  return config;
}

}  // namespace

class BalanceControllerNode final : public rclcpp::Node
{
public:
  BalanceControllerNode()
  : Node("balance_controller"),
    estimator_(
      declare_parameter<double>("wheel_radius_m", 0.085),
      declare_parameter<double>("wheel_track_width_m", 0.40)),
    controller_(read_controller_config(*this)),
    state_(RunState::kWaitingForInterfaces),
    started_at_(SteadyClock::now()),
    last_pause_retry_at_(SteadyClock::now())
  {
    control_rate_hz_ = declare_parameter<double>("control_rate_hz", 100.0);
    feedback_timeout_s_ = declare_parameter<double>("feedback_timeout_s", 0.25);
    interface_timeout_s_ = declare_parameter<double>("interface_timeout_s", 60.0);
    startup_feedback_timeout_s_ =
      declare_parameter<double>("startup_feedback_timeout_s", 3.0);
    tilt_fault_rad_ = declare_parameter<double>("tilt_fault_rad", 0.5235987756);
    max_wheel_speed_rad_s_ = declare_parameter<double>("max_wheel_speed_rad_s", 25.0);
    max_linear_speed_m_s_ = declare_parameter<double>("max_linear_speed_m_s", 0.50);
    max_yaw_rate_rad_s_ = declare_parameter<double>("max_yaw_rate_rad_s", 1.50);
    cmd_vel_timeout_s_ = declare_parameter<double>("cmd_vel_timeout_s", 0.25);
    lift_command_timeout_s_ = declare_parameter<double>("lift_command_timeout_s", 0.15);
    lift_speed_m_s_ = declare_parameter<double>("lift_speed_m_s", 0.02);
    min_body_height_m_ = declare_parameter<double>("min_body_height_m", 0.468);
    max_body_height_m_ = declare_parameter<double>("max_body_height_m", 0.545);
    hip_z_offset_m_ = declare_parameter<double>("hip_z_offset_m", -0.02);
    thigh_length_m_ = declare_parameter<double>("thigh_length_m", 0.22);
    calf_length_m_ = declare_parameter<double>("calf_length_m", 0.22);
    wheel_radius_m_ = get_parameter("wheel_radius_m").as_double();
    wheel_track_width_m_ = get_parameter("wheel_track_width_m").as_double();
    cmd_vel_topic_ = declare_parameter<std::string>("cmd_vel_topic", "/cmd_vel");
    cmd_lift_topic_ = declare_parameter<std::string>("cmd_lift_topic", "/cmd_lift");
    odom_topic_ = declare_parameter<std::string>("odom_topic", "/odom");
    leg_command_topic_ = declare_parameter<std::string>(
      "leg_command_topic", "/leg_trajectory_controller/joint_trajectory");
    wheel_effort_sign_ = declare_parameter<int>("wheel_effort_sign", 1);
    imu_topic_ = declare_parameter<std::string>("imu_topic", "/imu");
    joint_state_topic_ = declare_parameter<std::string>("joint_state_topic", "/joint_states");
    wheel_command_topic_ = declare_parameter<std::string>(
      "wheel_command_topic", "/wheel_effort_controller/commands");
    world_control_service_ = declare_parameter<std::string>(
      "world_control_service", "/world/empty/control");

    validate_node_parameters();

    imu_subscription_ = create_subscription<sensor_msgs::msg::Imu>(
      imu_topic_, rclcpp::SensorDataQoS(),
      std::bind(&BalanceControllerNode::on_imu, this, std::placeholders::_1));
    joint_state_subscription_ = create_subscription<sensor_msgs::msg::JointState>(
      joint_state_topic_, rclcpp::SensorDataQoS(),
      std::bind(&BalanceControllerNode::on_joint_state, this, std::placeholders::_1));
    wheel_command_publisher_ = create_publisher<std_msgs::msg::Float64MultiArray>(
      wheel_command_topic_, rclcpp::QoS(10));
    leg_command_publisher_ = create_publisher<trajectory_msgs::msg::JointTrajectory>(
      leg_command_topic_, rclcpp::QoS(10));
    odom_publisher_ = create_publisher<nav_msgs::msg::Odometry>(odom_topic_, rclcpp::QoS(10));
    cmd_vel_subscription_ = create_subscription<geometry_msgs::msg::Twist>(
      cmd_vel_topic_, rclcpp::QoS(10),
      std::bind(&BalanceControllerNode::on_cmd_vel, this, std::placeholders::_1));
    lift_subscription_ = create_subscription<std_msgs::msg::Int8>(
      cmd_lift_topic_, rclcpp::QoS(10),
      std::bind(&BalanceControllerNode::on_lift, this, std::placeholders::_1));
    world_control_client_ = create_client<ros_gz_interfaces::srv::ControlWorld>(
      world_control_service_);
    const auto control_period = std::chrono::duration<double>(1.0 / control_rate_hz_);
    control_timer_ = create_timer(
      control_period, std::bind(&BalanceControllerNode::control_tick, this));
    manager_timer_ = create_wall_timer(
      std::chrono::milliseconds(20),
      std::bind(&BalanceControllerNode::manager_tick, this));

    RCLCPP_INFO(
      get_logger(),
      "Balance controller waiting for IMU, joint states, wheel controller, and Gazebo control service");
  }

private:
  void validate_node_parameters() const
  {
    if (!std::isfinite(control_rate_hz_) || control_rate_hz_ <= 0.0 || control_rate_hz_ > 1000.0) {
      throw std::invalid_argument("control_rate_hz must be in (0, 1000]");
    }
    if (!std::isfinite(feedback_timeout_s_) || feedback_timeout_s_ <= 0.0) {
      throw std::invalid_argument("feedback_timeout_s must be finite and positive");
    }
    if (!std::isfinite(interface_timeout_s_) || interface_timeout_s_ <= 0.0) {
      throw std::invalid_argument("interface_timeout_s must be finite and positive");
    }
    if (!std::isfinite(startup_feedback_timeout_s_) || startup_feedback_timeout_s_ <= 0.0) {
      throw std::invalid_argument("startup_feedback_timeout_s must be finite and positive");
    }
    if (!std::isfinite(tilt_fault_rad_) || tilt_fault_rad_ <= 0.0 || tilt_fault_rad_ >= 1.57079632679) {
      throw std::invalid_argument("tilt_fault_rad must be between zero and pi/2");
    }
    if (
      !std::isfinite(max_wheel_speed_rad_s_) || max_wheel_speed_rad_s_ <= 0.0 ||
      max_wheel_speed_rad_s_ >= 30.0)
    {
      throw std::invalid_argument("max_wheel_speed_rad_s must be in (0, 30), below the model limit");
    }
    if (wheel_effort_sign_ != 1 && wheel_effort_sign_ != -1) {
      throw std::invalid_argument("wheel_effort_sign must be either 1 or -1");
    }
    if (!std::isfinite(max_linear_speed_m_s_) || max_linear_speed_m_s_ <= 0.0 ||
      !std::isfinite(max_yaw_rate_rad_s_) || max_yaw_rate_rad_s_ <= 0.0 ||
      !std::isfinite(cmd_vel_timeout_s_) || cmd_vel_timeout_s_ <= 0.0 ||
      !std::isfinite(lift_command_timeout_s_) || lift_command_timeout_s_ <= 0.0 ||
      !std::isfinite(lift_speed_m_s_) || lift_speed_m_s_ <= 0.0 ||
      !std::isfinite(min_body_height_m_) || !std::isfinite(max_body_height_m_) ||
      min_body_height_m_ >= max_body_height_m_ || !std::isfinite(hip_z_offset_m_) ||
      !std::isfinite(thigh_length_m_) || thigh_length_m_ <= 0.0 ||
      !std::isfinite(calf_length_m_) || calf_length_m_ <= 0.0 ||
      !std::isfinite(wheel_radius_m_) || wheel_radius_m_ <= 0.0 ||
      !std::isfinite(wheel_track_width_m_) || wheel_track_width_m_ <= 0.0)
    {
      throw std::invalid_argument("invalid drive, lift, or leg geometry parameters");
    }
    LegPosture low_posture;
    LegPosture high_posture;
    const bool valid_height_range =
      inverse_symmetric_leg_kinematics(
      min_body_height_m_, hip_z_offset_m_, thigh_length_m_, calf_length_m_,
      wheel_radius_m_, low_posture) &&
      inverse_symmetric_leg_kinematics(
      max_body_height_m_, hip_z_offset_m_, thigh_length_m_, calf_length_m_,
      wheel_radius_m_, high_posture) &&
      low_posture.hip_pitch_rad <= 1.4 && low_posture.knee_pitch_rad >= -2.2 &&
      high_posture.hip_pitch_rad <= 1.4 && high_posture.knee_pitch_rad >= -2.2;
    if (!valid_height_range) {
      throw std::invalid_argument("body height limits must be reachable by the symmetric leg posture");
    }
    if (
      imu_topic_.empty() || joint_state_topic_.empty() || wheel_command_topic_.empty() ||
      cmd_vel_topic_.empty() || cmd_lift_topic_.empty() || odom_topic_.empty() ||
      leg_command_topic_.empty() ||
      world_control_service_.empty())
    {
      throw std::invalid_argument("topic and service names must not be empty");
    }
  }

  void on_imu(const sensor_msgs::msg::Imu::SharedPtr message)
  {
    imu_received_at_ = SteadyClock::now();
    have_imu_ = true;

    if (message->orientation_covariance[0] == -1.0) {
      imu_valid_ = false;
      imu_error_ = "IMU reports orientation unavailable";
      return;
    }

    const auto & q = message->orientation;
    const double rate = message->angular_velocity.y;
    imu_valid_ = std::isfinite(q.x) && std::isfinite(q.y) && std::isfinite(q.z) &&
      std::isfinite(q.w) && std::isfinite(rate) &&
      std::hypot(std::hypot(q.x, q.y), std::hypot(q.z, q.w)) > 1e-12;

    if (!imu_valid_) {
      imu_error_ = "IMU orientation quaternion or pitch rate is invalid";
      return;
    }

    imu_qx_ = q.x;
    imu_qy_ = q.y;
    imu_qz_ = q.z;
    imu_qw_ = q.w;
    pitch_rate_rad_s_ = rate;
    imu_error_.clear();
  }

  void on_joint_state(const sensor_msgs::msg::JointState::SharedPtr message)
  {
    joint_state_received_at_ = SteadyClock::now();
    have_joint_state_ = true;
    joint_state_valid_ = false;

    if (message->name.size() != message->velocity.size() ||
      message->name.size() != message->position.size())
    {
      joint_state_error_ = "joint_states name, position, and velocity arrays have different lengths";
      return;
    }

    const auto left = std::find(message->name.begin(), message->name.end(), "left_wheel_joint");
    const auto right = std::find(message->name.begin(), message->name.end(), "right_wheel_joint");
    const auto hip = std::find(message->name.begin(), message->name.end(), "left_hip_pitch_joint");
    const auto knee = std::find(message->name.begin(), message->name.end(), "left_knee_pitch_joint");
    const auto right_hip = std::find(message->name.begin(), message->name.end(), "right_hip_pitch_joint");
    const auto right_knee = std::find(message->name.begin(), message->name.end(), "right_knee_pitch_joint");
    if (left == message->name.end() || right == message->name.end() ||
      hip == message->name.end() || knee == message->name.end() ||
      right_hip == message->name.end() || right_knee == message->name.end())
    {
      joint_state_error_ = "joint_states is missing wheel or leg joints";
      return;
    }

    const auto left_index = static_cast<std::size_t>(std::distance(message->name.begin(), left));
    const auto right_index = static_cast<std::size_t>(std::distance(message->name.begin(), right));
    const auto hip_index = static_cast<std::size_t>(std::distance(message->name.begin(), hip));
    const auto knee_index = static_cast<std::size_t>(std::distance(message->name.begin(), knee));
    const auto right_hip_index = static_cast<std::size_t>(std::distance(message->name.begin(), right_hip));
    const auto right_knee_index = static_cast<std::size_t>(std::distance(message->name.begin(), right_knee));
    const double left_rate = message->velocity[left_index];
    const double right_rate = message->velocity[right_index];
    const double hip_position = message->position[hip_index];
    const double knee_position = message->position[knee_index];
    const double hip_rate = message->velocity[hip_index];
    const double knee_rate = message->velocity[knee_index];
    const double right_hip_position = message->position[right_hip_index];
    const double right_knee_position = message->position[right_knee_index];
    const double right_hip_rate = message->velocity[right_hip_index];
    const double right_knee_rate = message->velocity[right_knee_index];
    if (!std::isfinite(left_rate) || !std::isfinite(right_rate)) {
      joint_state_error_ = "wheel joint velocity contains a non-finite value";
      return;
    }

    if (!std::isfinite(hip_position) || !std::isfinite(knee_position) ||
      !std::isfinite(hip_rate) || !std::isfinite(knee_rate) ||
      !std::isfinite(right_hip_position) || !std::isfinite(right_knee_position) ||
      !std::isfinite(right_hip_rate) || !std::isfinite(right_knee_rate))
    {
      joint_state_error_ = "leg joint position contains a non-finite value";
      return;
    }
    left_wheel_rate_rad_s_ = left_rate;
    right_wheel_rate_rad_s_ = right_rate;
    left_hip_pitch_rad_ = hip_position;
    left_knee_pitch_rad_ = knee_position;
    left_hip_pitch_rate_rad_s_ = hip_rate;
    left_knee_pitch_rate_rad_s_ = knee_rate;
    right_hip_pitch_rad_ = right_hip_position;
    right_knee_pitch_rad_ = right_knee_position;
    right_hip_pitch_rate_rad_s_ = right_hip_rate;
    right_knee_pitch_rate_rad_s_ = right_knee_rate;
    const double left_body_height_m = estimate_body_height(
      hip_position, knee_position, hip_z_offset_m_, thigh_length_m_, calf_length_m_, wheel_radius_m_);
    const double right_body_height_m = estimate_body_height(
      right_hip_position, right_knee_position, hip_z_offset_m_, thigh_length_m_, calf_length_m_, wheel_radius_m_);
    body_height_m_ = 0.5 * (left_body_height_m + right_body_height_m);
    if (!std::isfinite(body_height_m_)) {
      joint_state_error_ = "estimated body height is invalid";
      return;
    }
    if (!height_target_initialized_) {
      target_body_height_m_ = std::clamp(body_height_m_, min_body_height_m_, max_body_height_m_);
      height_target_initialized_ = true;
    }
    joint_state_valid_ = true;
    joint_state_error_.clear();
  }

  bool feedback_is_fresh(std::string & reason) const
  {
    if (!have_imu_) {
      reason = "no IMU message received";
      return false;
    }
    if (!have_joint_state_) {
      reason = "no joint_states message received";
      return false;
    }

    const auto now = SteadyClock::now();
    const double imu_age_s = std::chrono::duration<double>(now - imu_received_at_).count();
    const double joints_age_s =
      std::chrono::duration<double>(now - joint_state_received_at_).count();
    if (imu_age_s > feedback_timeout_s_) {
      reason = "IMU feedback timed out";
      return false;
    }
    if (joints_age_s > feedback_timeout_s_) {
      reason = "joint_states feedback timed out";
      return false;
    }
    if (!imu_valid_) {
      reason = imu_error_;
      return false;
    }
    if (!joint_state_valid_) {
      reason = joint_state_error_;
      return false;
    }
    return true;
  }

  bool estimate_current_state(BalanceState & state, std::string & reason) const
  {
    if (!feedback_is_fresh(reason)) {
      return false;
    }
    if (!estimator_.estimate(
        imu_qx_, imu_qy_, imu_qz_, imu_qw_, pitch_rate_rad_s_,
        left_wheel_rate_rad_s_, right_wheel_rate_rad_s_, state))
    {
      reason = "state estimator rejected the latest feedback";
      return false;
    }
    return true;
  }

  bool interfaces_are_ready() const
  {
    return world_control_client_->service_is_ready() &&
      imu_subscription_->get_publisher_count() > 0 &&
      joint_state_subscription_->get_publisher_count() > 0 &&
      wheel_command_publisher_->get_subscription_count() > 0 &&
      leg_command_publisher_->get_subscription_count() > 0;
  }

  void on_cmd_vel(const geometry_msgs::msg::Twist::SharedPtr message)
  {
    const double linear = message->linear.x;
    const double angular = message->angular.z;
    if (!std::isfinite(linear) || !std::isfinite(angular)) {
      RCLCPP_WARN_THROTTLE(get_logger(), *get_clock(), 2000, "Ignoring non-finite /cmd_vel input");
      target_linear_m_s_ = 0.0;
      target_yaw_rate_rad_s_ = 0.0;
      controller_.set_target_velocity(0.0, 0.0);
      last_cmd_vel_received_at_ = SteadyClock::now();
      return;
    }
    if (posture_motion_lock_ && (std::abs(linear) > 1e-3 || std::abs(angular) > 1e-3)) {
      return;
    }
    target_linear_m_s_ = std::clamp(linear, -max_linear_speed_m_s_, max_linear_speed_m_s_);
    target_yaw_rate_rad_s_ = std::clamp(angular, -max_yaw_rate_rad_s_, max_yaw_rate_rad_s_);
    controller_.set_target_velocity(target_linear_m_s_, target_yaw_rate_rad_s_);
    last_cmd_vel_received_at_ = SteadyClock::now();
  }

  void on_lift(const std_msgs::msg::Int8::SharedPtr message)
  {
    if (message->data < -1 || message->data > 1) {
      RCLCPP_WARN_THROTTLE(get_logger(), *get_clock(), 2000, "Ignoring invalid /cmd_lift direction");
      lift_direction_ = 0;
      return;
    }
    lift_direction_ = message->data;
    last_lift_command_received_at_ = SteadyClock::now();
  }

  void publish_leg_target(const LegPosture & posture)
  {
    trajectory_msgs::msg::JointTrajectory trajectory;
    trajectory.header.stamp = get_clock()->now();
    trajectory.joint_names = {
      "left_hip_roll_joint", "left_hip_pitch_joint", "left_knee_pitch_joint",
      "right_hip_roll_joint", "right_hip_pitch_joint", "right_knee_pitch_joint"};
    trajectory_msgs::msg::JointTrajectoryPoint point;
    point.positions = {
      0.0, posture.hip_pitch_rad, posture.knee_pitch_rad,
      0.0, posture.hip_pitch_rad, posture.knee_pitch_rad};
    point.time_from_start.sec = 0;
    point.time_from_start.nanosec = 150000000;
    trajectory.points.push_back(point);
    leg_command_publisher_->publish(trajectory);
    last_leg_command_sim_time_ = get_clock()->now();
  }

  void update_lift(const BalanceState & state, double dt_s)
  {
    const auto wall_now = SteadyClock::now();
    if (std::chrono::duration<double>(wall_now - last_lift_command_received_at_).count() >
      lift_command_timeout_s_)
    {
      lift_direction_ = 0;
    }
    const bool commanded_stopped = std::abs(target_linear_m_s_) < 0.01 &&
      std::abs(target_yaw_rate_rad_s_) < 0.03;
    const bool moving_slowly = std::abs(state.forward_speed_m_s) < 0.04 &&
      std::abs(state.yaw_rate_rad_s) < 0.10 &&
      std::abs(state.left_wheel_rate_rad_s) < 0.5 &&
      std::abs(state.right_wheel_rate_rad_s) < 0.5;
    if (commanded_stopped && moving_slowly) {
      if (!stationary_since_.has_value()) {
        stationary_since_ = wall_now;
      }
    } else {
      stationary_since_.reset();
    }

    if (!posture_motion_lock_ && lift_direction_ != 0 && stationary_since_.has_value() &&
      std::chrono::duration<double>(wall_now - *stationary_since_).count() >= 0.25)
    {
      posture_motion_lock_ = true;
      target_linear_m_s_ = 0.0;
      target_yaw_rate_rad_s_ = 0.0;
      controller_.set_target_velocity(0.0, 0.0);
      controller_.set_speed_control_enabled(false);
      posture_settled_since_.reset();
      RCLCPP_INFO(get_logger(), "Robot stopped. Height adjustment is active.");
    }
    if (!posture_motion_lock_ || !height_target_initialized_) {
      return;
    }
    if (lift_direction_ != 0) {
      target_body_height_m_ = std::clamp(
        target_body_height_m_ + lift_direction_ * lift_speed_m_s_ * dt_s,
        min_body_height_m_, max_body_height_m_);
    }
    LegPosture target;
    if (!inverse_symmetric_leg_kinematics(
        target_body_height_m_, hip_z_offset_m_, thigh_length_m_, calf_length_m_,
        wheel_radius_m_, target) || target.hip_pitch_rad > 1.4 ||
      target.knee_pitch_rad < -2.2 || target.knee_pitch_rad > 0.3)
    {
      enter_fault("requested body height is outside the leg inverse-kinematic range");
      return;
    }
    const auto sim_now = get_clock()->now();
    if ((sim_now - last_leg_command_sim_time_).seconds() >= 0.10) {
      publish_leg_target(target);
    }
    const bool posture_reached =
      std::abs(left_hip_pitch_rad_ - target.hip_pitch_rad) < 0.035 &&
      std::abs(left_knee_pitch_rad_ - target.knee_pitch_rad) < 0.05 &&
      std::abs(left_hip_pitch_rate_rad_s_) < 0.15 &&
      std::abs(left_knee_pitch_rate_rad_s_) < 0.20 &&
      std::abs(right_hip_pitch_rad_ - target.hip_pitch_rad) < 0.035 &&
      std::abs(right_knee_pitch_rad_ - target.knee_pitch_rad) < 0.05 &&
      std::abs(right_hip_pitch_rate_rad_s_) < 0.15 &&
      std::abs(right_knee_pitch_rate_rad_s_) < 0.20;
    if (lift_direction_ == 0 && posture_reached) {
      if (!posture_settled_since_.has_value()) {
        posture_settled_since_ = wall_now;
      } else if (std::chrono::duration<double>(wall_now - *posture_settled_since_).count() >= 0.25) {
        posture_motion_lock_ = false;
        controller_.set_speed_control_enabled(true);
        RCLCPP_INFO(
          get_logger(), "Leg posture settled at %.3f m. Driving commands are enabled.",
          target_body_height_m_);
      }
    } else {
      posture_settled_since_.reset();
    }
  }

  void publish_odometry(const BalanceState & state, double dt_s)
  {
    odom_x_m_ += state.forward_speed_m_s * std::cos(state.yaw_rad) * dt_s;
    odom_y_m_ += state.forward_speed_m_s * std::sin(state.yaw_rad) * dt_s;
    nav_msgs::msg::Odometry odom;
    odom.header.stamp = get_clock()->now();
    odom.header.frame_id = "odom";
    odom.child_frame_id = "base_link";
    odom.pose.pose.position.x = odom_x_m_;
    odom.pose.pose.position.y = odom_y_m_;
    // On the flat empty world, leg FK plus wheel radius gives world base_link height.
    odom.pose.pose.position.z = state.body_height_m;
    const double q_norm = std::hypot(std::hypot(imu_qx_, imu_qy_), std::hypot(imu_qz_, imu_qw_));
    if (q_norm > 1e-12) {
      odom.pose.pose.orientation.x = imu_qx_ / q_norm;
      odom.pose.pose.orientation.y = imu_qy_ / q_norm;
      odom.pose.pose.orientation.z = imu_qz_ / q_norm;
      odom.pose.pose.orientation.w = imu_qw_ / q_norm;
    }
    odom.twist.twist.linear.x = state.forward_speed_m_s;
    odom.twist.twist.angular.z = state.yaw_rate_rad_s;
    odom_publisher_->publish(odom);
  }

  void manager_tick()
  {
    const auto now = SteadyClock::now();
    if (std::chrono::duration<double>(now - last_cmd_vel_received_at_).count() >
      cmd_vel_timeout_s_ &&
      (std::abs(target_linear_m_s_) > 1e-4 || std::abs(target_yaw_rate_rad_s_) > 1e-4))
    {
      target_linear_m_s_ = 0.0;
      target_yaw_rate_rad_s_ = 0.0;
      controller_.set_target_velocity(0.0, 0.0);
      last_cmd_vel_received_at_ = now;
      RCLCPP_WARN(get_logger(), "cmd_vel timed out. Returning to zero-speed balance.");
    }
    if (state_ == RunState::kWaitingForInterfaces) {
      const double waited_s = std::chrono::duration<double>(now - started_at_).count();
      if (waited_s > interface_timeout_s_) {
        enter_fault("timed out waiting for Gazebo and ROS controller interfaces");
        return;
      }
      if (interfaces_are_ready()) {
        RCLCPP_INFO(
          get_logger(),
          "Sensor topics and wheel command interface are ready. Unpausing Gazebo so ros2_control can activate.");
        state_ = RunState::kUnpausePending;
        send_world_control(false);
      }
      return;
    }

    if (state_ == RunState::kWaitingForFeedback) {
      const double waited_s =
        std::chrono::duration<double>(now - feedback_wait_started_at_).count();
      if (waited_s > startup_feedback_timeout_s_) {
        std::string reason;
        if (!feedback_is_fresh(reason)) {
          enter_fault("no valid initial feedback after unpausing Gazebo: " + reason);
        } else {
          enter_fault("no valid initial feedback after unpausing Gazebo");
        }
      }
      return;
    }

    if (state_ == RunState::kBalancing) {
      std::string reason;
      if (!feedback_is_fresh(reason)) {
        enter_fault("feedback fault while balancing: " + reason);
      }
      return;
    }

    if (state_ == RunState::kFault && !world_control_pending_ && !fault_pause_confirmed_) {
      const double since_retry_s =
        std::chrono::duration<double>(now - last_pause_retry_at_).count();
      if (since_retry_s >= 0.5 && world_control_client_->service_is_ready()) {
        last_pause_retry_at_ = now;
        send_world_control(true);
      }
    }
  }

  void send_world_control(bool pause)
  {
    if (world_control_pending_ || !world_control_client_->service_is_ready()) {
      return;
    }

    auto request = std::make_shared<ros_gz_interfaces::srv::ControlWorld::Request>();
    request->world_control.pause = pause;
    world_control_pending_ = true;
    world_control_client_->async_send_request(
      request,
      [this, pause](rclcpp::Client<ros_gz_interfaces::srv::ControlWorld>::SharedFuture future) {
        world_control_pending_ = false;
        const auto response = future.get();
        if (!response->success) {
          if (pause) {
            fault_pause_confirmed_ = false;
            RCLCPP_ERROR(get_logger(), "Gazebo rejected the pause request for fault '%s'", fault_reason_.c_str());
            return;
          }
          enter_fault("Gazebo rejected the startup unpause request");
          return;
        }

        if (pause) {
          fault_pause_confirmed_ = true;
          RCLCPP_ERROR(get_logger(), "Gazebo is paused. Manual inspection is required before restarting.");
        } else if (state_ == RunState::kUnpausePending) {
          state_ = RunState::kWaitingForFeedback;
          feedback_wait_started_at_ = SteadyClock::now();
          RCLCPP_INFO(get_logger(), "Gazebo is running. Waiting for the first valid IMU and wheel feedback.");
        }
      });
  }

  void control_tick()
  {
    if (state_ != RunState::kWaitingForFeedback && state_ != RunState::kBalancing) {
      return;
    }

    BalanceState state;
    std::string reason;
    if (!estimate_current_state(state, reason)) {
      if (state_ == RunState::kBalancing) {
        enter_fault("feedback fault while balancing: " + reason);
      }
      return;
    }

    if (std::abs(state.pitch_rad) >= tilt_fault_rad_) {
      enter_fault("pitch exceeded tilt_fault_rad before a safe control update");
      return;
    }
    if (
      std::abs(state.left_wheel_rate_rad_s) >= max_wheel_speed_rad_s_ ||
      std::abs(state.right_wheel_rate_rad_s) >= max_wheel_speed_rad_s_)
    {
      enter_fault("wheel speed exceeded max_wheel_speed_rad_s");
      return;
    }
    state.body_height_m = body_height_m_;

    double dt_s = 1.0 / control_rate_hz_;
    const auto simulation_time = get_clock()->now();
    if (last_control_sim_time_.has_value()) {
      const double measured_dt_s = (simulation_time - *last_control_sim_time_).seconds();
      if (!std::isfinite(measured_dt_s) || measured_dt_s <= 0.0) {
        return;
      }
      dt_s = std::min(measured_dt_s, 0.05);
    }

    if (state_ == RunState::kBalancing) {
      update_lift(state, dt_s);
      if (state_ == RunState::kFault) {
        return;
      }
    }
    publish_odometry(state, dt_s);

    const auto command = controller_.update(state, dt_s);
    if (!command.valid) {
      enter_fault("balance controller rejected the estimated state");
      return;
    }

    publish_command(command.left_nm, command.right_nm);
    last_control_sim_time_ = simulation_time;

    const auto wall_now = SteadyClock::now();
    if (std::chrono::duration<double>(wall_now - last_status_log_at_).count() >= 1.0) {
      RCLCPP_INFO(
        get_logger(),
        "pitch=%.3f rad pitch_rate=%.3f rad/s speed=%.3f m/s yaw_rate=%.3f rad/s height=%.3f m wheel_rates=[%.2f, %.2f] rad/s torque=[%.2f, %.2f] Nm",
        state.pitch_rad,
        state.pitch_rate_rad_s,
        state.forward_speed_m_s,
        state.yaw_rate_rad_s,
        state.body_height_m,
        state.left_wheel_rate_rad_s,
        state.right_wheel_rate_rad_s,
        command.left_nm,
        command.right_nm);
      last_status_log_at_ = wall_now;
    }

    if (state_ == RunState::kWaitingForFeedback) {
      state_ = RunState::kBalancing;
      RCLCPP_INFO(
        get_logger(), "First valid feedback received. Balance and velocity control are active.");
    }
  }

  void publish_command(double left_nm, double right_nm)
  {
    std_msgs::msg::Float64MultiArray message;
    message.data = {
      static_cast<double>(wheel_effort_sign_) * left_nm,
      static_cast<double>(wheel_effort_sign_) * right_nm};
    wheel_command_publisher_->publish(message);
  }

  void enter_fault(const std::string & reason)
  {
    if (state_ == RunState::kFault) {
      return;
    }
    state_ = RunState::kFault;
    fault_reason_ = reason;
    controller_.reset();
    publish_command(0.0, 0.0);
    fault_pause_confirmed_ = false;
    last_pause_retry_at_ = SteadyClock::now();
    RCLCPP_ERROR(get_logger(), "Balance controller fault. %s", fault_reason_.c_str());
    send_world_control(true);
  }

  StateEstimator estimator_;
  BalanceController controller_;

  rclcpp::Subscription<sensor_msgs::msg::Imu>::SharedPtr imu_subscription_;
  rclcpp::Subscription<sensor_msgs::msg::JointState>::SharedPtr joint_state_subscription_;
  rclcpp::Subscription<geometry_msgs::msg::Twist>::SharedPtr cmd_vel_subscription_;
  rclcpp::Subscription<std_msgs::msg::Int8>::SharedPtr lift_subscription_;
  rclcpp::Publisher<std_msgs::msg::Float64MultiArray>::SharedPtr wheel_command_publisher_;
  rclcpp::Publisher<trajectory_msgs::msg::JointTrajectory>::SharedPtr leg_command_publisher_;
  rclcpp::Publisher<nav_msgs::msg::Odometry>::SharedPtr odom_publisher_;
  rclcpp::Client<ros_gz_interfaces::srv::ControlWorld>::SharedPtr world_control_client_;
  rclcpp::TimerBase::SharedPtr control_timer_;
  rclcpp::TimerBase::SharedPtr manager_timer_;

  RunState state_;
  SteadyClock::time_point started_at_;
  SteadyClock::time_point feedback_wait_started_at_{};
  SteadyClock::time_point last_pause_retry_at_;
  SteadyClock::time_point last_status_log_at_{};
  std::optional<rclcpp::Time> last_control_sim_time_;
  rclcpp::Time last_leg_command_sim_time_{0, 0, RCL_ROS_TIME};
  std::optional<SteadyClock::time_point> stationary_since_;
  std::optional<SteadyClock::time_point> posture_settled_since_;
  SteadyClock::time_point last_cmd_vel_received_at_{};
  SteadyClock::time_point last_lift_command_received_at_{};
  bool world_control_pending_{false};
  bool fault_pause_confirmed_{false};

  bool have_imu_{false};
  bool imu_valid_{false};
  SteadyClock::time_point imu_received_at_{};
  double imu_qx_{0.0};
  double imu_qy_{0.0};
  double imu_qz_{0.0};
  double imu_qw_{1.0};
  double pitch_rate_rad_s_{0.0};
  std::string imu_error_{"no IMU message received"};

  bool have_joint_state_{false};
  bool joint_state_valid_{false};
  SteadyClock::time_point joint_state_received_at_{};
  double left_wheel_rate_rad_s_{0.0};
  double right_wheel_rate_rad_s_{0.0};
  double left_hip_pitch_rad_{0.0};
  double left_knee_pitch_rad_{0.0};
  double left_hip_pitch_rate_rad_s_{0.0};
  double left_knee_pitch_rate_rad_s_{0.0};
  double right_hip_pitch_rad_{0.0};
  double right_knee_pitch_rad_{0.0};
  double right_hip_pitch_rate_rad_s_{0.0};
  double right_knee_pitch_rate_rad_s_{0.0};
  double body_height_m_{0.501};
  double target_body_height_m_{0.501};
  double target_linear_m_s_{0.0};
  double target_yaw_rate_rad_s_{0.0};
  double odom_x_m_{0.0};
  double odom_y_m_{0.0};
  std::string joint_state_error_{"no joint_states message received"};

  double control_rate_hz_{100.0};
  double feedback_timeout_s_{0.25};
  double interface_timeout_s_{60.0};
  double startup_feedback_timeout_s_{3.0};
  double tilt_fault_rad_{0.5235987756};
  double max_wheel_speed_rad_s_{25.0};
  double max_linear_speed_m_s_{0.50};
  double max_yaw_rate_rad_s_{1.50};
  double cmd_vel_timeout_s_{0.25};
  double lift_command_timeout_s_{0.15};
  double lift_speed_m_s_{0.02};
  double min_body_height_m_{0.468};
  double max_body_height_m_{0.545};
  double hip_z_offset_m_{-0.02};
  double thigh_length_m_{0.22};
  double calf_length_m_{0.22};
  double wheel_radius_m_{0.085};
  double wheel_track_width_m_{0.40};
  int wheel_effort_sign_{1};
  std::string imu_topic_;
  std::string joint_state_topic_;
  std::string wheel_command_topic_;
  std::string cmd_vel_topic_;
  std::string cmd_lift_topic_;
  std::string odom_topic_;
  std::string leg_command_topic_;
  std::string world_control_service_;
  std::string fault_reason_;
  std::int8_t lift_direction_{0};
  bool height_target_initialized_{false};
  bool posture_motion_lock_{false};
};

}  // namespace prodev_control

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  try {
    rclcpp::spin(std::make_shared<prodev_control::BalanceControllerNode>());
  } catch (const std::exception & exception) {
    RCLCPP_FATAL(rclcpp::get_logger("balance_controller"), "Node startup failed: %s", exception.what());
    rclcpp::shutdown();
    return 1;
  }
  rclcpp::shutdown();
  return 0;
}
