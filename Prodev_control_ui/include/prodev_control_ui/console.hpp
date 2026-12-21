// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <QPixmap>
#include <QSet>
#include <QSvgRenderer>
#include <QTimer>
#include <QWidget>

#include <chrono>
#include <cstdint>
#include <functional>
#include <limits>
#include <map>
#include <optional>
#include <vector>

class QAbstractButton;
class QLabel;
class QSlider;

namespace prodev_control_ui {

struct OdometrySample {
  double linear;
  double angular;
  std::chrono::steady_clock::time_point received;
  double height = std::numeric_limits<double>::quiet_NaN();
};

class Console : public QWidget {
public:
  using SendCommand = std::function<void(double, double)>;
  using SendJump = std::function<void()>;
  using SendLift = std::function<void(std::int8_t)>;
  using ReadOdometry = std::function<std::optional<OdometrySample>()>;

  Console(SendCommand send, SendJump send_jump, SendLift send_lift, ReadOdometry read,
          bool jump_enabled = true);

protected:
  bool eventFilter(QObject *object, QEvent *event) override;
  void closeEvent(QCloseEvent *event) override;
  void resizeEvent(QResizeEvent *event) override;
  void paintEvent(QPaintEvent *event) override;

private:
  void addControl(QWidget *widget, const QString &name);
  QLabel *addLabel(const QString &name, const QString &description, int pixels,
                   bool numeric, const QString &color);
  QSlider *addSlider(const QString &name, const QString &description, int maximum, int initial);
  void input(int key, bool pressed, bool keyboard);
  void jumpInput(bool pressed, bool keyboard);
  void stop();
  void deactivateControls();
  void sendCurrent(bool drive, bool lift);
  bool driving() const;
  void refreshOdometry();
  void refreshTargets();
  bool held(int key) const;

  SendCommand send_;
  SendJump send_jump_;
  SendLift send_lift_;
  ReadOdometry read_;
  bool jump_enabled_ = true;
  QSvgRenderer artwork_;
  QPixmap background_;
  std::vector<std::pair<QWidget *, QRectF>> controls_;
  std::map<int, QAbstractButton *> buttons_;
  QSet<int> keys_, mouse_;
  bool space_held_ = false;
  bool stop_button_held_ = false;
  bool jump_key_held_ = false;
  bool jump_button_held_ = false;
  QTimer jump_feedback_timer_;
  QLabel *status_, *command_, *linear_reading_, *angular_reading_, *height_reading_;
  QLabel *linear_target_, *angular_target_;
  QSlider *linear_slider_, *angular_slider_;
};

}  // namespace prodev_control_ui
