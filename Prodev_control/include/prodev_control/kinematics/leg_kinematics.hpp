#pragma once

#include "prodev_control/common/balance_types.hpp"

namespace prodev_control
{

double estimate_body_height(
  double hip_pitch_rad, double knee_pitch_rad, double hip_z_offset_m,
  double thigh_length_m, double calf_length_m, double wheel_radius_m);

bool inverse_symmetric_leg_kinematics(
  double body_height_m, double hip_z_offset_m, double thigh_length_m,
  double calf_length_m, double wheel_radius_m, LegPosture & posture);

}  // namespace prodev_control
