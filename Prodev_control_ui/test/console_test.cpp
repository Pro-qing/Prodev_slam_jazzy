// SPDX-License-Identifier: GPL-3.0-only
#include "prodev_control_ui/console.hpp"

#include <QAbstractButton>
#include <QApplication>
#include <QKeyEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QSlider>
#include <QTest>
#include <gtest/gtest.h>

using namespace std::chrono_literals;
using prodev_control_ui::Console;
using prodev_control_ui::OdometrySample;

namespace {

class Driving : public ::testing::Test {
protected:
  std::vector<std::pair<double, double>> commands;
  int jumps = 0;
  std::vector<std::int8_t> lifts;
  std::optional<OdometrySample> feedback;
  Console window{[this](double linear, double angular) { commands.emplace_back(linear, angular); },
                 [this] { ++jumps; },
                 [this](std::int8_t direction) { lifts.push_back(direction); },
                 [this] { return feedback; }};

  void SetUp() override {
    window.show();
    window.activateWindow();
    ASSERT_TRUE(QTest::qWaitForWindowActive(&window));
  }
  void expectCommand(double linear, double angular) {
    ASSERT_FALSE(commands.empty());
    EXPECT_DOUBLE_EQ(commands.back().first, linear);
    EXPECT_DOUBLE_EQ(commands.back().second, angular);
  }
  void press(Qt::Key key) { QTest::keyPress(&window, key); }
  void release(Qt::Key key) { QTest::keyRelease(&window, key); }
};

TEST_F(Driving, LiftRepeatsIndependentlyAndOppositeKeysCancel) {
  press(Qt::Key_Q);
  ASSERT_EQ(lifts, (std::vector<std::int8_t>{1}));
  ASSERT_TRUE(QTest::qWaitFor([&] { return lifts.size() >= 3; }, 1000));
  window.findChild<QSlider *>("linear-slider")->setValue(35);
  EXPECT_TRUE(commands.empty());
  press(Qt::Key_E);
  EXPECT_EQ(lifts.back(), 0);
  release(Qt::Key_Q);
  EXPECT_EQ(lifts.back(), -1);
  press(Qt::Key_W);
  press(Qt::Key_A);
  expectCommand(.35, .6);
  auto *command = window.findChild<QLabel *>("command");
  EXPECT_EQ(command->text(), QStringLiteral("前进 · 左转 · 下降"));
  release(Qt::Key_E);
  EXPECT_EQ(lifts.back(), 0);
  EXPECT_EQ(command->text(), QStringLiteral("前进 · 左转"));
  const auto stopped = lifts.size();
  const auto before = commands.size();
  ASSERT_TRUE(QTest::qWaitFor([&] { return commands.size() > before; }, 1000));
  EXPECT_EQ(lifts.size(), stopped);
  expectCommand(.35, .6);
}

TEST_F(Driving, LiftButtonsFlankForwardAndShareKeyboardState) {
  auto *up = window.findChild<QAbstractButton *>("raise");
  auto *down = window.findChild<QAbstractButton *>("lower");
  auto *forward = window.findChild<QAbstractButton *>("forward");
  ASSERT_TRUE(up && down && forward);
  for (const auto &size : {QSize(1280, 800), QSize(800, 500)}) {
    window.resize(size);
    EXPECT_EQ(up->size(), forward->size());
    EXPECT_EQ(down->size(), forward->size());
    EXPECT_EQ(up->y(), forward->y());
    EXPECT_EQ(down->y(), forward->y());
    EXPECT_LT(up->geometry().right(), forward->x());
    EXPECT_GT(down->x(), forward->geometry().right());
  }
  QTest::mousePress(up, Qt::LeftButton);
  ASSERT_FALSE(lifts.empty());
  press(Qt::Key_Q);
  QTest::mouseRelease(up, Qt::LeftButton);
  EXPECT_TRUE(up->isChecked());
  EXPECT_EQ(lifts.back(), 1);
  release(Qt::Key_Q);
  EXPECT_FALSE(up->isChecked());
  EXPECT_EQ(lifts.back(), 0);
  QTest::mousePress(down, Qt::LeftButton);
  EXPECT_EQ(lifts.back(), -1);
  QTest::mouseRelease(down, Qt::LeftButton);
  EXPECT_EQ(lifts.back(), 0);
  EXPECT_TRUE(commands.empty());
}

TEST_F(Driving, StopAndDeactivationClearLift) {
  press(Qt::Key_Q);
  press(Qt::Key_Space);
  ASSERT_FALSE(lifts.empty());
  EXPECT_EQ(lifts.back(), 0);
  press(Qt::Key_E);
  release(Qt::Key_Space);
  QTest::qWait(120);
  EXPECT_EQ(lifts.back(), 0);
  release(Qt::Key_Q);
  release(Qt::Key_E);
  press(Qt::Key_E);
  EXPECT_EQ(lifts.back(), -1);
  QEvent deactivate(QEvent::WindowDeactivate);
  QApplication::sendEvent(&window, &deactivate);
  EXPECT_EQ(lifts.back(), 0);
  release(Qt::Key_E);
  press(Qt::Key_Q);
  EXPECT_EQ(lifts.back(), 1);
  window.close();
  EXPECT_EQ(lifts.back(), 0);
}

TEST_F(Driving, CombinesAxesAndReleasesImmediately) {
  press(Qt::Key_W);
  expectCommand(.2, 0);
  press(Qt::Key_A);
  expectCommand(.2, .6);
  press(Qt::Key_S);
  expectCommand(0, .6);
  release(Qt::Key_S);
  expectCommand(.2, .6);
  release(Qt::Key_A);
  expectCommand(.2, 0);
  release(Qt::Key_W);
  expectCommand(0, 0);
  press(Qt::Key_S);
  press(Qt::Key_D);
  expectCommand(-.2, -.6);
  press(Qt::Key_Space);
  expectCommand(0, 0);
  release(Qt::Key_Space);
  release(Qt::Key_D);
  release(Qt::Key_S);
  expectCommand(0, 0);
}

TEST_F(Driving, SeparateMouseAndKeyboardHoldsAndStopOverride) {
  auto *button = window.findChild<QAbstractButton *>("forward");
  auto *stop = window.findChild<QAbstractButton *>("stop");
  ASSERT_TRUE(button && stop);
  ASSERT_GT(button->width(), 80);
  press(Qt::Key_W);
  QTest::mousePress(button, Qt::LeftButton);
  release(Qt::Key_W);
  expectCommand(.2, 0);
  QTest::mouseRelease(button, Qt::LeftButton);
  expectCommand(0, 0);
  press(Qt::Key_A);
  QTest::mousePress(stop, Qt::LeftButton);
  expectCommand(0, 0);
  press(Qt::Key_W);
  expectCommand(0, 0);
  QTest::mouseRelease(stop, Qt::LeftButton);
  expectCommand(0, 0);
  release(Qt::Key_W);
  release(Qt::Key_A);
  press(Qt::Key_A);
  expectCommand(0, .6);
}

TEST_F(Driving, FocusLossIgnoresAutoRepeatsAndCloseStops) {
  press(Qt::Key_W);
  QEvent deactivate(QEvent::WindowDeactivate);
  QApplication::sendEvent(&window, &deactivate);
  expectCommand(0, 0);
  QKeyEvent repeat(QEvent::KeyPress, Qt::Key_W, Qt::NoModifier, "w", true);
  QApplication::sendEvent(&window, &repeat);
  expectCommand(0, 0);
  release(Qt::Key_W);
  press(Qt::Key_S);
  expectCommand(-.2, 0);
  window.close();
  expectCommand(0, 0);
}

TEST_F(Driving, ArrowsAdjustOnlyTheIntendedSliderEvenWithFocus) {
  auto *linear = window.findChild<QSlider *>("linear-slider");
  auto *angular = window.findChild<QSlider *>("angular-slider");
  ASSERT_TRUE(linear && angular);
  angular->setFocus();
  QTest::keyClick(angular, Qt::Key_Up);
  QTest::keyClick(angular, Qt::Key_Left);
  EXPECT_EQ(linear->value(), 25);
  EXPECT_EQ(angular->value(), 50);
  EXPECT_EQ(window.findChild<QLabel *>("linear-target")->text(), "0.25 m/s");
  EXPECT_EQ(window.findChild<QLabel *>("angular-target")->text(), "0.50 rad/s");
  linear->setFocus();
  QTest::keyClick(linear, Qt::Key_Down);
  QTest::keyClick(linear, Qt::Key_Right);
  EXPECT_EQ(linear->value(), 20);
  EXPECT_EQ(angular->value(), 60);
  EXPECT_TRUE(commands.empty());
  EXPECT_TRUE(lifts.empty());
}

TEST_F(Driving, RepeatedArrowsClampAtBothLimits) {
  auto *linear = window.findChild<QSlider *>("linear-slider");
  auto *angular = window.findChild<QSlider *>("angular-slider");
  ASSERT_TRUE(linear && angular);
  auto repeat = [this](Qt::Key key) {
    QKeyEvent event(QEvent::KeyPress, key, Qt::NoModifier, QString(), true);
    QApplication::sendEvent(&window, &event);
  };
  linear->setValue(48);
  angular->setValue(147);
  repeat(Qt::Key_Up);
  repeat(Qt::Key_Right);
  EXPECT_EQ(linear->value(), 50);
  EXPECT_EQ(angular->value(), 150);
  for (int count = 0; count < 16; ++count) {
    repeat(Qt::Key_Down);
    repeat(Qt::Key_Left);
  }
  EXPECT_EQ(linear->value(), 0);
  EXPECT_EQ(angular->value(), 0);
  EXPECT_TRUE(commands.empty());
}

TEST_F(Driving, ArrowsUpdateDrivingImmediatelyWithoutChangingOtherActions) {
  press(Qt::Key_S);
  press(Qt::Key_D);
  press(Qt::Key_Q);
  press(Qt::Key_J);
  QTest::keyClick(&window, Qt::Key_Up);
  expectCommand(-.25, -.6);
  QTest::keyClick(&window, Qt::Key_Right);
  expectCommand(-.25, -.7);
  EXPECT_EQ(jumps, 1);
  ASSERT_FALSE(lifts.empty());
  EXPECT_EQ(lifts.back(), 1);
  press(Qt::Key_Space);
  const auto stopped = commands.size();
  QTest::keyClick(&window, Qt::Key_Left);
  EXPECT_EQ(commands.size(), stopped);
  expectCommand(0, 0);
  EXPECT_EQ(lifts.back(), 0);
}

TEST_F(Driving, AdjustsSetpointsAndRepeatsOnlyWhileHeld) {
  auto *linear = window.findChild<QSlider *>("linear-slider");
  auto *angular = window.findChild<QSlider *>("angular-slider");
  ASSERT_TRUE(linear && angular);
  ASSERT_GT(linear->width(), 200);
  linear->setValue(35);
  EXPECT_TRUE(commands.empty());
  press(Qt::Key_S);
  press(Qt::Key_D);
  angular->setValue(90);
  expectCommand(-.35, -.90);
  const auto before = commands.size();
  QTest::qWait(180);
  EXPECT_GE(commands.size(), before + 2);
  release(Qt::Key_D);
  release(Qt::Key_S);
  expectCommand(0, 0);
  linear->setValue(0);
  press(Qt::Key_W);
  expectCommand(0, 0);
  EXPECT_EQ(window.findChild<QLabel *>("command")->text(), QStringLiteral("停车"));
  release(Qt::Key_W);
  const auto stopped = commands.size();
  QTest::qWait(120);
  EXPECT_EQ(commands.size(), stopped);
}

TEST_F(Driving, SeparatesSetpointsFromFeedbackAndRecoversFromTimeout) {
  auto *state = window.findChild<QLabel *>("status");
  auto *linear = window.findChild<QLabel *>("linear-reading");
  auto *angular = window.findChild<QLabel *>("angular-reading");
  auto *height = window.findChild<QLabel *>("height-reading");
  ASSERT_TRUE(state && linear && angular && height);
  EXPECT_EQ(state->text(), QStringLiteral("等待里程计"));
  EXPECT_EQ(linear->text(), QStringLiteral("—"));
  EXPECT_EQ(height->text(), QStringLiteral("—"));
  feedback = OdometrySample{.18, -.3, std::chrono::steady_clock::now(), .501};
  QTest::qWait(80);
  EXPECT_EQ(linear->text(), "+0.18");
  EXPECT_EQ(angular->text(), "-0.30");
  EXPECT_EQ(height->text(), "0.501 m");
  EXPECT_EQ(state->text(), QStringLiteral("里程计在线"));
  feedback->received -= 1100ms;
  QTest::qWait(80);
  EXPECT_EQ(state->text(), QStringLiteral("里程计未更新"));
  EXPECT_EQ(angular->text(), QStringLiteral("—"));
  feedback = OdometrySample{-.03, .12, std::chrono::steady_clock::now(), .498};
  QTest::qWait(80);
  EXPECT_EQ(linear->text(), "-0.03");
  EXPECT_EQ(angular->text(), "+0.12");
  EXPECT_EQ(height->text(), "0.498 m");
}

TEST(DisabledJump, IntegratedLaunchCanDisableButtonAndJKey) {
  int jumps = 0;
  Console window([](double, double) {}, [&] { ++jumps; }, [](std::int8_t) {}, [] {
    return std::optional<OdometrySample>{};
  }, false);
  window.show();
  window.activateWindow();
  ASSERT_TRUE(QTest::qWaitForWindowActive(&window));
  auto *jump = window.findChild<QAbstractButton *>("jump");
  ASSERT_TRUE(jump);
  EXPECT_FALSE(jump->isEnabled());
  QTest::keyClick(&window, Qt::Key_J);
  QTest::mouseClick(jump, Qt::LeftButton);
  EXPECT_EQ(jumps, 0);
}

TEST_F(Driving, JumpIsOneShotUntilBothKeyboardAndMouseAreReleased) {
  auto *jump = window.findChild<QAbstractButton *>("jump");
  auto *back = window.findChild<QAbstractButton *>("back");
  ASSERT_TRUE(jump && back);
  EXPECT_EQ(jump->geometry().top(), back->geometry().top());
  EXPECT_GT(jump->geometry().left(), back->geometry().right());

  press(Qt::Key_J);
  EXPECT_EQ(jumps, 1);
  EXPECT_TRUE(jump->isChecked());
  QKeyEvent repeat_release(QEvent::KeyRelease, Qt::Key_J, Qt::NoModifier, "j", true);
  QKeyEvent repeat_press(QEvent::KeyPress, Qt::Key_J, Qt::NoModifier, "j", true);
  QApplication::sendEvent(&window, &repeat_release);
  QApplication::sendEvent(&window, &repeat_press);
  EXPECT_TRUE(QTest::qWaitFor([jump] { return !jump->isChecked(); }, 2000));
  EXPECT_EQ(jumps, 1);

  QTest::mousePress(jump, Qt::LeftButton);
  release(Qt::Key_J);
  const QPoint outside(-10, 20);
  QMouseEvent drag(QEvent::MouseMove, outside, Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
  QApplication::sendEvent(jump, &drag);
  press(Qt::Key_J);
  EXPECT_EQ(jumps, 1);
  release(Qt::Key_J);
  QTest::mouseRelease(jump, Qt::LeftButton, Qt::NoModifier, outside);
  QTest::mouseClick(jump, Qt::LeftButton);
  EXPECT_EQ(jumps, 2);
  EXPECT_TRUE(jump->isChecked());
  EXPECT_TRUE(commands.empty());
}

TEST_F(Driving, JumpPreservesDrivingAndDoesNotKeepVelocityTimerActive) {
  auto *command = window.findChild<QLabel *>("command");
  ASSERT_TRUE(command);
  press(Qt::Key_W);
  const auto before = commands.size();
  press(Qt::Key_J);
  EXPECT_EQ(jumps, 1);
  EXPECT_EQ(commands.size(), before);
  EXPECT_EQ(command->text(), QStringLiteral("前进"));
  ASSERT_TRUE(QTest::qWaitFor([&] { return commands.size() >= before + 3; }, 1000));
  for (const auto &[linear, angular] : commands) {
    EXPECT_DOUBLE_EQ(linear, .2);
    EXPECT_DOUBLE_EQ(angular, 0);
  }
  release(Qt::Key_W);
  expectCommand(0, 0);
  const auto stopped = commands.size();
  QTest::qWait(130);
  release(Qt::Key_J);
  EXPECT_EQ(commands.size(), stopped);
  EXPECT_EQ(jumps, 1);
}

TEST_F(Driving, BothStopControlsBlockJumpAndDiscardSuppressedPresses) {
  auto *jump = window.findChild<QAbstractButton *>("jump");
  auto *stop = window.findChild<QAbstractButton *>("stop");
  ASSERT_TRUE(jump && stop);
  press(Qt::Key_Space);
  QTest::mouseClick(jump, Qt::LeftButton);
  QTest::mousePress(stop, Qt::LeftButton);
  release(Qt::Key_Space);
  press(Qt::Key_J);
  QTest::mouseRelease(stop, Qt::LeftButton);
  QTest::mouseClick(jump, Qt::LeftButton);
  EXPECT_EQ(jumps, 0);
  EXPECT_FALSE(jump->isChecked());
  release(Qt::Key_J);

  QTest::mousePress(jump, Qt::LeftButton);
  EXPECT_EQ(jumps, 1);
  press(Qt::Key_Space);
  release(Qt::Key_Space);
  press(Qt::Key_J);
  EXPECT_EQ(jumps, 1);
  release(Qt::Key_J);
  QTest::mouseRelease(jump, Qt::LeftButton);
  press(Qt::Key_J);
  EXPECT_EQ(jumps, 2);
  release(Qt::Key_J);
}

TEST_F(Driving, RefocusingRequiresANewJumpPress) {
  auto *jump = window.findChild<QAbstractButton *>("jump");
  ASSERT_TRUE(jump);
  press(Qt::Key_J);
  EXPECT_EQ(jumps, 1);
  QWidget other;
  other.show();
  other.activateWindow();
  ASSERT_TRUE(QTest::qWaitForWindowActive(&other));
  EXPECT_FALSE(jump->isChecked());
  window.activateWindow();
  ASSERT_TRUE(QTest::qWaitForWindowActive(&window));
  QKeyEvent repeat(QEvent::KeyPress, Qt::Key_J, Qt::NoModifier, "j", true);
  QApplication::sendEvent(&window, &repeat);
  release(Qt::Key_J);
  EXPECT_EQ(jumps, 1);
  QTest::mouseClick(jump, Qt::LeftButton);
  EXPECT_EQ(jumps, 2);
  window.close();
  EXPECT_EQ(jumps, 2);
}

}  // namespace

int main(int argc, char **argv) {
  ::testing::InitGoogleTest(&argc, argv);
  QApplication app(argc, argv);
  return RUN_ALL_TESTS();
}
