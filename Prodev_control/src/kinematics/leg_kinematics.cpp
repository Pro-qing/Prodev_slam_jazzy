#include "prodev_control/kinematics/leg_kinematics.hpp"

#include <cmath>

namespace prodev_control
{

double estimate_body_height(
  double hip_pitch_rad, double knee_pitch_rad, double hip_z_offset_m,
  double thigh_length_m, double calf_length_m, double wheel_radius_m)
{
  return thigh_length_m * std::cos(hip_pitch_rad) +
         calf_length_m * std::cos(hip_pitch_rad + knee_pitch_rad) +
         wheel_radius_m - hip_z_offset_m;
}

bool inverse_symmetric_leg_kinematics(
  double body_height_m, double hip_z_offset_m, double thigh_length_m,
  double calf_length_m, double wheel_radius_m, LegPosture & posture)
{
  if (
    !std::isfinite(body_height_m) || !std::isfinite(hip_z_offset_m) ||
    !std::isfinite(thigh_length_m) || !std::isfinite(calf_length_m) ||
    !std::isfinite(wheel_radius_m) || thigh_length_m <= 0.0 ||
    calf_length_m <= 0.0 || wheel_radius_m <= 0.0 ||
    std::abs(thigh_length_m - calf_length_m) > 1e-9)
  {
    return false;
  }

  // Equal link lengths allow a symmetric V posture whose foot stays below the hip.
  const double vertical_drop = body_height_m - wheel_radius_m + hip_z_offset_m;
  const double reach = thigh_length_m + calf_length_m;
  const double cosine = vertical_drop / reach;
  if (cosine < 0.0 || cosine > 1.0) {
    return false;
  }
  const double half_angle = std::acos(cosine);
  posture.hip_pitch_rad = half_angle;
  posture.knee_pitch_rad = -2.0 * half_angle;
  return std::isfinite(posture.hip_pitch_rad) && std::isfinite(posture.knee_pitch_rad);
}

}  // namespace prodev_control
