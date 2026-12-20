#include "prodev_control/controller/balance_controller.hpp"
#include "prodev_control/estimator/state_estimator.hpp"
#include "prodev_control/kinematics/leg_kinematics.hpp"

#include <cmath>
#include <limits>
#include <stdexcept>

#include "gtest/gtest.h"

namespace prodev_control
{
namespace
{

BalanceState valid_state()
{
  BalanceState state;
  state.valid = true;
  return state;
}

TEST(StateEstimatorTest, ComputesPitchFromNormalizedQuaternion)
{
  StateEstimator estimator(0.085);
  const double pitch = 0.2;
  BalanceState state;

  const bool valid = estimator.estimate(
    0.0, std::sin(pitch / 2.0), 0.0, std::cos(pitch / 2.0),
    0.0, 0.0, 0.0, state);

  ASSERT_TRUE(valid);
  EXPECT_TRUE(state.valid);
  EXPECT_NEAR(state.pitch_rad, pitch, 1e-12);
}

TEST(StateEstimatorTest, NormalizesQuaternionAndEstimatesForwardSpeed)
{
  StateEstimator estimator(0.085);
  BalanceState state;

  const bool valid = estimator.estimate(
    0.0, 0.0, 0.0, 2.0, 0.2, 1.0, 3.0, state);

  ASSERT_TRUE(valid);
  EXPECT_NEAR(state.pitch_rad, 0.0, 1e-12);
  EXPECT_NEAR(state.forward_speed_m_s, 0.187, 1e-12);
}

TEST(StateEstimatorTest, EstimatesYawAndYawRateFromDifferentialWheelMotion)
{
  StateEstimator estimator(0.085, 0.40);
  BalanceState state;
  const double yaw = 0.3;
  ASSERT_TRUE(estimator.estimate(
    0.0, 0.0, std::sin(yaw / 2.0), std::cos(yaw / 2.0),
    0.0, 0.0, 2.0, state));
  EXPECT_NEAR(state.yaw_rad, yaw, 1e-12);
  EXPECT_NEAR(state.yaw_rate_rad_s, 0.425, 1e-12);
}

TEST(StateEstimatorTest, RejectsZeroQuaternionAndNonFiniteValues)
{
  StateEstimator estimator(0.085);
  BalanceState state = valid_state();

  EXPECT_FALSE(estimator.estimate(0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, state));
  EXPECT_FALSE(state.valid);
  EXPECT_FALSE(estimator.estimate(
    std::numeric_limits<double>::quiet_NaN(), 0.0, 0.0, 1.0,
    0.0, 0.0, 0.0, state));
}

TEST(StateEstimatorTest, RejectsInvalidWheelGeometry)
{
  EXPECT_THROW(StateEstimator(0.0), std::invalid_argument);
  EXPECT_THROW(StateEstimator(0.085, 0.0), std::invalid_argument);
  EXPECT_THROW(StateEstimator(std::numeric_limits<double>::infinity()), std::invalid_argument);
}

TEST(BalanceControllerTest, ProducesPitchDampingTorque)
{
  BalanceControllerConfig config;
  config.pitch_trim_rad = 0.0;
  config.pitch_kp = 0.0;
  config.pitch_kd = 4.0;
  config.speed_kp = 0.0;
  config.speed_ki = 0.0;
  config.max_pitch_offset_rad = 0.0;
  config.max_speed_integral_m = 0.0;
  BalanceController controller(config);
  auto state = valid_state();
  state.pitch_rate_rad_s = 0.5;

  const auto command = controller.update(state, 0.01);

  ASSERT_TRUE(command.valid);
  EXPECT_NEAR(command.left_nm, 2.0, 1e-12);
  EXPECT_NEAR(command.right_nm, 2.0, 1e-12);
}

TEST(BalanceControllerTest, ClampsWheelTorque)
{
  BalanceControllerConfig config;
  config.pitch_trim_rad = 0.0;
  config.pitch_kp = 100.0;
  config.pitch_kd = 0.0;
  config.speed_kp = 0.0;
  config.speed_ki = 0.0;
  config.max_pitch_offset_rad = 0.0;
  config.max_wheel_torque_nm = 5.0;
  config.max_speed_integral_m = 0.0;
  BalanceController controller(config);
  auto state = valid_state();
  state.pitch_rad = 0.2;

  const auto command = controller.update(state, 0.01);

  ASSERT_TRUE(command.valid);
  EXPECT_DOUBLE_EQ(command.left_nm, 5.0);
  EXPECT_DOUBLE_EQ(command.right_nm, 5.0);
}

TEST(BalanceControllerTest, IntegratesSpeedErrorIntoPitchReference)
{
  BalanceControllerConfig config;
  config.pitch_trim_rad = 0.0;
  config.pitch_kp = 10.0;
  config.pitch_kd = 0.0;
  config.speed_kp = 0.0;
  config.speed_ki = 1.0;
  config.max_pitch_offset_rad = 0.2;
  config.max_speed_integral_m = 0.5;
  BalanceController controller(config);
  auto state = valid_state();
  state.forward_speed_m_s = -0.1;

  const auto command = controller.update(state, 0.1);

  ASSERT_TRUE(command.valid);
  EXPECT_NEAR(command.left_nm, -0.1, 1e-12);
  EXPECT_NEAR(command.right_nm, -0.1, 1e-12);
}

TEST(BalanceControllerTest, InvalidStateProducesNoCommandAndClearsIntegral)
{
  BalanceControllerConfig config;
  BalanceController controller(config);
  BalanceState invalid_state;

  const auto command = controller.update(invalid_state, 0.01);

  EXPECT_FALSE(command.valid);
  EXPECT_DOUBLE_EQ(command.left_nm, 0.0);
  EXPECT_DOUBLE_EQ(command.right_nm, 0.0);
}

TEST(BalanceControllerTest, MixesYawCommandDifferentiallyAndLimitsEachWheel)
{
  BalanceControllerConfig config;
  config.pitch_trim_rad = 0.0;
  config.pitch_kp = 0.0;
  config.pitch_kd = 0.0;
  config.speed_kp = 0.0;
  config.speed_ki = 0.0;
  config.max_pitch_offset_rad = 0.0;
  config.max_wheel_torque_nm = 0.75;
  config.max_speed_integral_m = 0.0;
  config.yaw_rate_kp = 2.0;
  config.max_yaw_torque_nm = 4.0;
  BalanceController controller(config);
  controller.set_target_velocity(0.0, 0.5);

  const auto command = controller.update(valid_state(), 0.01);

  ASSERT_TRUE(command.valid);
  EXPECT_NEAR(command.left_nm, -0.75, 1e-12);
  EXPECT_NEAR(command.right_nm, 0.75, 1e-12);
}

TEST(LegKinematicsTest, HeightInverseAndForwardKinematicsRoundTrip)
{
  for (const double height : {0.468, 0.501, 0.545}) {
    LegPosture posture;
    ASSERT_TRUE(inverse_symmetric_leg_kinematics(height, -0.02, 0.22, 0.22, 0.085, posture));
    EXPECT_NEAR(
      estimate_body_height(posture.hip_pitch_rad, posture.knee_pitch_rad, -0.02,
        0.22, 0.22, 0.085),
      height, 1e-12);
  }
}

TEST(LegKinematicsTest, RejectsUnreachableHeightAndUnequalLegLinks)
{
  LegPosture posture;
  EXPECT_FALSE(inverse_symmetric_leg_kinematics(0.60, -0.02, 0.22, 0.22, 0.085, posture));
  EXPECT_FALSE(inverse_symmetric_leg_kinematics(0.50, -0.02, 0.22, 0.20, 0.085, posture));
}

}  // namespace
}  // namespace prodev_control
