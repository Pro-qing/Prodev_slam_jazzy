#include "prodev_control/estimator/state_estimator.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace prodev_control
{

StateEstimator::StateEstimator(double wheel_radius_m, double wheel_track_width_m)
: wheel_radius_m_(wheel_radius_m), wheel_track_width_m_(wheel_track_width_m)
{
  if (!std::isfinite(wheel_radius_m_) || wheel_radius_m_ <= 0.0 ||
    !std::isfinite(wheel_track_width_m_) || wheel_track_width_m_ <= 0.0)
  {
    throw std::invalid_argument("wheel radius and track width must be finite and positive");
  }
}

bool StateEstimator::estimate(
  double qx,
  double qy,
  double qz,
  double qw,
  double pitch_rate_rad_s,
  double left_wheel_rate_rad_s,
  double right_wheel_rate_rad_s,
  BalanceState& state) const
{
  state = BalanceState{};

  if (
    !std::isfinite(qx) ||
    !std::isfinite(qy) ||
    !std::isfinite(qz) ||
    !std::isfinite(qw) ||
    !std::isfinite(pitch_rate_rad_s) ||
    !std::isfinite(left_wheel_rate_rad_s) ||
    !std::isfinite(right_wheel_rate_rad_s))
  {
    return false;
  }

  const double quaternion_norm = std::hypot(
    std::hypot(qx, qy),
    std::hypot(qz, qw));

  if (!std::isfinite(quaternion_norm) || quaternion_norm <= 1e-12) {
    return false;
  }

  const double x = qx / quaternion_norm;
  const double y = qy / quaternion_norm;
  const double z = qz / quaternion_norm;
  const double w = qw / quaternion_norm;

  const double sin_pitch = 2.0 * (w * y - z * x);
  const double pitch_rad = std::asin(
    std::clamp(sin_pitch, -1.0, 1.0));
  const double yaw_rad = std::atan2(2.0 * (w * z + x * y), 1.0 - 2.0 * (y * y + z * z));

  const double average_wheel_rate =
    0.5 * (left_wheel_rate_rad_s + right_wheel_rate_rad_s);

  const double forward_speed_m_s =
    wheel_radius_m_ * (average_wheel_rate + pitch_rate_rad_s);
  const double yaw_rate_rad_s = wheel_radius_m_ *
    (right_wheel_rate_rad_s - left_wheel_rate_rad_s) / wheel_track_width_m_;

  if (!std::isfinite(pitch_rad) || !std::isfinite(yaw_rad) ||
    !std::isfinite(forward_speed_m_s) || !std::isfinite(yaw_rate_rad_s))
  {
    return false;
  }

  state.pitch_rad = pitch_rad;
  state.pitch_rate_rad_s = pitch_rate_rad_s;
  state.yaw_rad = yaw_rad;
  state.yaw_rate_rad_s = yaw_rate_rad_s;
  state.left_wheel_rate_rad_s = left_wheel_rate_rad_s;
  state.right_wheel_rate_rad_s = right_wheel_rate_rad_s;
  state.forward_speed_m_s = forward_speed_m_s;
  state.valid = true;

  return true;
}

}  // namespace prodev_control
