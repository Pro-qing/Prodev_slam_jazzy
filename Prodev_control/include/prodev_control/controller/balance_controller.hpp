#pragma once

#include "prodev_control/common/balance_types.hpp"

namespace prodev_control
{

struct BalanceControllerConfig
{
  double pitch_trim_rad{0.0419};
  double target_speed_m_s{0.0};
  double target_yaw_rate_rad_s{0.0};

  double pitch_kp{0.0};
  double pitch_kd{0.0};
  double speed_kp{0.0};
  double speed_ki{0.0};

  double max_pitch_offset_rad{0.0};
  double max_wheel_torque_nm{25.0};
  double max_speed_integral_m{0.0};
  double yaw_rate_kp{0.0};
  double max_yaw_torque_nm{5.0};
  double pitch_trim_height_gain_rad_per_m{0.0};
  double reference_height_m{0.501};
  bool speed_control_enabled{true};
};

class BalanceController
{
public:
  explicit BalanceController(BalanceControllerConfig config);

  WheelTorqueCommand update(
    const BalanceState& state,
    double dt_s);

  void set_target_velocity(double linear_m_s, double yaw_rate_rad_s);
  void set_speed_control_enabled(bool enabled);

  void reset();

private:
  BalanceControllerConfig config_;
  double speed_error_integral_m_{0.0};
};

}  // namespace prodev_control
