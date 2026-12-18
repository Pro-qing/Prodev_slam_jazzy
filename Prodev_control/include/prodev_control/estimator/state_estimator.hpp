#pragma once

#include "prodev_control/common/balance_types.hpp"

namespace prodev_control
{

class StateEstimator
{

public:
    explicit StateEstimator(double wheel_radius_m);

    bool estimate(
        double qx,
        double qy,
        double qz,
        double qw,
        double pitch_rate_rad_s,
        double left_wheel_rate_rad_s,
        double right_wheel_rate_rad_s,
        BalanceState& state
    ) const;

private:
    double wheel_radius_m_;

};


} // namespace prodev_control