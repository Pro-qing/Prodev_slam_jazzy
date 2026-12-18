#pragma once

#include "prodev_control/common/balance_types.hpp"

namespace prodev_control
{

struct BalanceControllerConfig
{
  double pitch_trim_rad{0.0419};
  double target_speed_m_s{0.0};

  double pitch_kp{0.0};
  double pitch_kd{0.0};
  double speed_kp{0.0};
  double speed_ki{0.0};

  double max_pitch_offset_rad{0.0};
  double max_wheel_torque_nm{25.0};
  double max_speed_integral_m{0.0};
};

class BalanceController
{
public:
  explicit BalanceController(BalanceControllerConfig config);

  WheelTorqueCommand update(
    const BalanceState& state,
    double dt_s);

  void reset();

private:
  BalanceControllerConfig config_;
  double speed_error_integral_m_{0.0};
};

}  // namespace prodev_control