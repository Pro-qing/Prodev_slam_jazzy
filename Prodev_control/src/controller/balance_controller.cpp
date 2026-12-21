#include "prodev_control/controller/balance_controller.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <tuple>
#include <utility>

namespace prodev_control
{

BalanceController::BalanceController(BalanceControllerConfig config)
: config_(config)
{
  if (
    !std::isfinite(config_.pitch_trim_rad) ||
    !std::isfinite(config_.target_speed_m_s) ||
    !std::isfinite(config_.target_yaw_rate_rad_s) ||
    !std::isfinite(config_.pitch_kp) ||
    !std::isfinite(config_.pitch_kd) ||
    !std::isfinite(config_.speed_kp) ||
    !std::isfinite(config_.speed_ki) ||
    !std::isfinite(config_.max_pitch_offset_rad) ||
    !std::isfinite(config_.max_wheel_torque_nm) ||
    !std::isfinite(config_.max_speed_integral_m) ||
    !std::isfinite(config_.yaw_rate_kp) ||
    !std::isfinite(config_.max_yaw_torque_nm) ||
    !std::isfinite(config_.pitch_trim_height_gain_rad_per_m) ||
    !std::isfinite(config_.reference_height_m) ||
    config_.pitch_kp < 0.0 ||
    config_.pitch_kd < 0.0 ||
    config_.speed_kp < 0.0 ||
    config_.speed_ki < 0.0 ||
    config_.yaw_rate_kp < 0.0 ||
    config_.max_pitch_offset_rad < 0.0 ||
    config_.max_wheel_torque_nm <= 0.0 ||
    config_.max_wheel_torque_nm > 25.0 ||
    config_.max_speed_integral_m < 0.0 ||
    config_.max_yaw_torque_nm < 0.0 || config_.max_yaw_torque_nm > 25.0)
  {
    throw std::invalid_argument("invalid balance controller configuration");
  }
}

WheelTorqueCommand BalanceController::update(
  const BalanceState& state,
  double dt_s)
{
  WheelTorqueCommand command{};

  if (
    !state.valid ||
    !std::isfinite(dt_s) ||
    dt_s <= 0.0 ||
    !std::isfinite(state.pitch_rad) ||
    !std::isfinite(state.pitch_rate_rad_s) ||
    !std::isfinite(state.yaw_rate_rad_s) ||
    !std::isfinite(state.body_height_m) ||
    !std::isfinite(state.left_wheel_rate_rad_s) ||
    !std::isfinite(state.right_wheel_rate_rad_s) ||
    !std::isfinite(state.forward_speed_m_s))
  {
    reset();
    return command;
  }

  const double speed_error = config_.speed_control_enabled ?
    config_.target_speed_m_s - state.forward_speed_m_s : 0.0;

  const double candidate_integral = std::clamp(
    speed_error_integral_m_ + speed_error * dt_s,
    -config_.max_speed_integral_m,
    config_.max_speed_integral_m);

  const auto evaluate = [this, &state, speed_error](double integral_value) {
    const double raw_pitch_offset =
      config_.speed_kp * speed_error +
      config_.speed_ki * integral_value;

    const double pitch_offset = std::clamp(
      raw_pitch_offset,
      -config_.max_pitch_offset_rad,
      config_.max_pitch_offset_rad);

    const double pitch_reference = config_.pitch_trim_rad +
      config_.pitch_trim_height_gain_rad_per_m *
      (state.body_height_m - config_.reference_height_m) + pitch_offset;

    const double raw_torque =
      config_.pitch_kp * (state.pitch_rad - pitch_reference) +
      config_.pitch_kd * state.pitch_rate_rad_s;

    const double yaw_torque = std::clamp(
      config_.yaw_rate_kp * (config_.target_yaw_rate_rad_s - state.yaw_rate_rad_s),
      -config_.max_yaw_torque_nm, config_.max_yaw_torque_nm);
    return std::tuple<double, double, double>{raw_pitch_offset, raw_torque, yaw_torque};
  };

  const auto current_result = evaluate(speed_error_integral_m_);
  const auto candidate_result = evaluate(candidate_integral);

  if (
    !std::isfinite(std::get<0>(current_result)) ||
    !std::isfinite(std::get<1>(current_result)) ||
    !std::isfinite(std::get<0>(candidate_result)) ||
    !std::isfinite(std::get<1>(candidate_result)))
  {
    reset();
    return command;
  }

  const bool pitch_limit_worsens =
    (std::get<0>(candidate_result) > config_.max_pitch_offset_rad &&
     speed_error > 0.0) ||
    (std::get<0>(candidate_result) < -config_.max_pitch_offset_rad &&
     speed_error < 0.0);

  const bool torque_limit_worsens =
    std::abs(std::get<1>(candidate_result)) > config_.max_wheel_torque_nm &&
    std::abs(std::get<1>(candidate_result)) >= std::abs(std::get<1>(current_result));

  if (!pitch_limit_worsens && !torque_limit_worsens) {
    speed_error_integral_m_ = candidate_integral;
  }

  const auto final_result = evaluate(speed_error_integral_m_);

  if (!std::isfinite(std::get<1>(final_result)) || !std::isfinite(std::get<2>(final_result))) {
    reset();
    return command;
  }

  const double limited_torque = std::clamp(
    std::get<1>(final_result),
    -config_.max_wheel_torque_nm,
    config_.max_wheel_torque_nm);

  command.left_nm = std::clamp(
    limited_torque - std::get<2>(final_result),
    -config_.max_wheel_torque_nm, config_.max_wheel_torque_nm);
  command.right_nm = std::clamp(
    limited_torque + std::get<2>(final_result),
    -config_.max_wheel_torque_nm, config_.max_wheel_torque_nm);
  command.valid = true;

  return command;
}

void BalanceController::set_target_velocity(double linear_m_s, double yaw_rate_rad_s)
{
  if (std::isfinite(linear_m_s) && std::isfinite(yaw_rate_rad_s)) {
    config_.target_speed_m_s = linear_m_s;
    config_.target_yaw_rate_rad_s = yaw_rate_rad_s;
  }
}

void BalanceController::set_speed_control_enabled(bool enabled)
{
  config_.speed_control_enabled = enabled;
  if (!enabled) {
    speed_error_integral_m_ = 0.0;
  }
}

void BalanceController::reset()
{
  speed_error_integral_m_ = 0.0;
}

}  // namespace prodev_control
