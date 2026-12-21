#pragma once

namespace prodev_control
{

struct BalanceState
{
  double pitch_rad{0.0};
  double pitch_rate_rad_s{0.0};
  double yaw_rad{0.0};
  double yaw_rate_rad_s{0.0};
  double body_height_m{0.501};
  double left_wheel_rate_rad_s{0.0};
  double right_wheel_rate_rad_s{0.0};
  double forward_speed_m_s{0.0};
  bool valid{false};
};

struct WheelTorqueCommand
{
  double left_nm{0.0};
  double right_nm{0.0};
  bool valid{false};
};

struct LegPosture
{
  double hip_pitch_rad{0.0};
  double knee_pitch_rad{0.0};
};

}  // namespace prodev_control
