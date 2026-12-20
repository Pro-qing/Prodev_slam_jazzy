// SPDX-License-Identifier: GPL-3.0-only
#include "prodev_control_ui/console.hpp"

#include <QAbstractButton>
#include <QApplication>
#include <QCloseEvent>
#include <QKeyEvent>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QSlider>
#include <QTimer>
#include <QVariant>

#include <cmath>
#include <utility>

namespace prodev_control_ui {
namespace {

struct ButtonBinding {
  const char *name;
  const char *label;
  int key;
};
constexpr ButtonBinding buttonBindings[] = {
    {"raise", "上升", Qt::Key_Q}, {"lower", "下降", Qt::Key_E},
    {"forward", "前进", Qt::Key_W}, {"back", "后退", Qt::Key_S},
    {"left", "左转", Qt::Key_A}, {"right", "右转", Qt::Key_D},
    {"stop", "停车", Qt::Key_Space}, {"jump", "跳越", Qt::Key_J}};

class DriveButton : public QAbstractButton {
public:
  DriveButton(QSvgRenderer &art, const ButtonBinding &binding, QWidget *parent)
      : QAbstractButton(parent), art_(art), element_(QStringLiteral("key-") + binding.name),
        hold_until_release_(binding.key == Qt::Key_J || binding.key == Qt::Key_Space) {
    setText(QString::fromUtf8(binding.label));
    setAccessibleName(text());
    setCursor(Qt::PointingHandCursor);
  }

protected:
  void paintEvent(QPaintEvent *) override {
    QPainter painter(this);
    QString element = element_;
    if (isChecked() && element_ != "key-stop") {
      element += "-on";
    }
    art_.render(&painter, element, QRectF(rect()).adjusted(1, 1, -1, -1));
    if (!isEnabled()) {
      painter.fillRect(rect().adjusted(1, 1, -1, -1), QColor(243, 243, 236, 170));
    }
    if (hasFocus()) {
      painter.setPen(QPen(QColor("#42695e"), 1, Qt::DashLine));
      painter.drawRoundedRect(rect().adjusted(3, 3, -3, -4), 9, 9);
    }
  }

  // Stop and jump stay held through a drag until the physical mouse release.
  bool hitButton(const QPoint &position) const override {
    return (hold_until_release_ && isDown()) || QAbstractButton::hitButton(position);
  }
  void mouseMoveEvent(QMouseEvent *event) override {
    if (isDown() && !hitButton(event->pos())) {
      setDown(false);
      emit released();
    }
    event->accept();
  }
  void nextCheckState() override {}  // Visual state also includes keyboard holds.

private:
  QSvgRenderer &art_;
  QString element_;
  bool hold_until_release_;
};

QString signedSpeed(double speed) {
  if (!std::isfinite(speed)) {
    return QStringLiteral("—");
  }
  return QString::asprintf("%+.2f", std::abs(speed) < 0.005 ? 0.0 : speed);
}

}  // namespace

Console::Console(SendCommand send, SendJump send_jump, SendLift send_lift, ReadOdometry read,
                 bool jump_enabled)
    : send_(std::move(send)), send_jump_(std::move(send_jump)), send_lift_(std::move(send_lift)),
      read_(std::move(read)), jump_enabled_(jump_enabled),
      artwork_(QStringLiteral(":/teleop-console.svg")) {
  setWindowTitle("车辆遥控 · Prodev");
  setMinimumSize(800, 500);
  for (const auto &binding : buttonBindings) {
    auto *button = new DriveButton(artwork_, binding, this);
    button->setCheckable(true);
    button->setFocusPolicy(Qt::ClickFocus);
    addControl(button, binding.name);
    buttons_.emplace(binding.key, button);
    connect(button, &QAbstractButton::pressed, this, [this, key = binding.key] { input(key, true, false); });
    connect(button, &QAbstractButton::released, this, [this, key = binding.key] { input(key, false, false); });
  }
  auto *jump = buttons_.at(Qt::Key_J);
  jump->setEnabled(jump_enabled_);
  if (!jump_enabled_) {
    jump->setToolTip(QStringLiteral("轮腿仿真暂未接入跳跃控制"));
  }
  jump_feedback_timer_.setSingleShot(true);
  jump_feedback_timer_.setInterval(750);
  connect(&jump_feedback_timer_, &QTimer::timeout, jump, [jump] { jump->setChecked(false); });
  status_ = addLabel("status", "里程计状态", 17, false, "#284d40");
  status_->setAlignment(Qt::AlignCenter);
  command_ = addLabel("command", "当前指令", 24, false, "#b9e8ca");
  command_->setText("停车");
  linear_reading_ = addLabel("linear-reading", "实测线速度 (m/s)", 42, true, "#203c35");
  angular_reading_ = addLabel("angular-reading", "实测角速度 (rad/s)", 42, true, "#203c35");
  height_reading_ = addLabel("height-reading", "机身高度 (m)", 42, true, "#203c35");
  linear_target_ = addLabel("linear-target", "目标线速度", 22, true, "#087b67");
  angular_target_ = addLabel("angular-target", "目标角速度", 22, true, "#087b67");
  linear_slider_ = addSlider("linear-slider", "目标线速度 (m/s)", 50, 20);
  angular_slider_ = addSlider("angular-slider", "目标角速度 (rad/s)", 150, 60);
  for (auto *slider : {linear_slider_, angular_slider_}) {
    connect(slider, &QSlider::valueChanged, this, [this] {
      refreshTargets();
      if (driving()) {
        sendCurrent(true, false);
      }
    });
  }
  refreshTargets();
  refreshOdometry();
  qApp->installEventFilter(this);
  auto *timer = new QTimer(this);
  timer->setTimerType(Qt::PreciseTimer);
  connect(timer, &QTimer::timeout, this, [this] {
    if (!keys_.isEmpty() || !mouse_.isEmpty()) {
      sendCurrent(driving(), held(Qt::Key_Q) || held(Qt::Key_E));
    }
    refreshOdometry();
  });
  timer->start(50);
  resize(1280, 800);
}

void Console::addControl(QWidget *widget, const QString &name) {
  widget->setObjectName(name);
  controls_.emplace_back(widget, artwork_.boundsOnElement("slot-" + name));
}

QLabel *Console::addLabel(const QString &name, const QString &description, int pixels,
                          bool numeric, const QString &color) {
  auto *label = new QLabel(this);
  label->setAccessibleName(description);
  label->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
  label->setAttribute(Qt::WA_TransparentForMouseEvents);
  label->setProperty("designPixels", pixels);
  QFont font(numeric ? "DejaVu Sans Mono" : "Noto Sans CJK SC");
  font.setWeight(QFont::DemiBold);
  label->setFont(font);
  auto palette = label->palette();
  palette.setColor(QPalette::WindowText, QColor(color));
  label->setPalette(palette);
  addControl(label, name);
  return label;
}

QSlider *Console::addSlider(const QString &name, const QString &description, int maximum, int initial) {
  auto *slider = new QSlider(Qt::Horizontal, this);
  slider->setAccessibleName(description);
  slider->setRange(0, maximum);
  slider->setValue(initial);
  slider->setCursor(Qt::PointingHandCursor);
  addControl(slider, name);
  return slider;
}

bool Console::held(int key) const { return keys_.contains(key) || mouse_.contains(key); }

bool Console::driving() const {
  return held(Qt::Key_W) || held(Qt::Key_S) || held(Qt::Key_A) || held(Qt::Key_D);
}

void Console::jumpInput(bool pressed, bool keyboard) {
  if (!jump_enabled_) {
    return;
  }
  const bool was_held = jump_key_held_ || jump_button_held_;
  (keyboard ? jump_key_held_ : jump_button_held_) = pressed;
  if (pressed && !was_held && !space_held_ && !stop_button_held_) {
    send_jump_();
    buttons_.at(Qt::Key_J)->setChecked(true);
    jump_feedback_timer_.start();
  }
}

void Console::input(int key, bool pressed, bool keyboard) {
  if (key == Qt::Key_J) {
    jumpInput(pressed, keyboard);
    return;
  }
  if (key == Qt::Key_Space) {
    (keyboard ? space_held_ : stop_button_held_) = pressed;
    if (pressed) {
      stop();
    }
    return;
  }
  auto &source = keyboard ? keys_ : mouse_;
  if (pressed) {
    if (space_held_ || stop_button_held_ || source.contains(key)) {
      return;
    }
    source.insert(key);
  } else if (!source.remove(key)) {
    return;
  }
  buttons_.at(key)->setChecked(held(key));
  const bool lift = key == Qt::Key_Q || key == Qt::Key_E;
  sendCurrent(!lift, lift);
}

void Console::stop() {
  for (int key : keys_ | mouse_) {
    auto *button = buttons_.at(key);
    button->setDown(false);
    button->setChecked(false);
  }
  keys_.clear();
  mouse_.clear();
  sendCurrent(true, true);
}

void Console::deactivateControls() {
  space_held_ = false;
  stop_button_held_ = false;
  jump_key_held_ = false;
  jump_button_held_ = false;
  buttons_.at(Qt::Key_Space)->setDown(false);
  buttons_.at(Qt::Key_J)->setDown(false);
  jump_feedback_timer_.stop();
  buttons_.at(Qt::Key_J)->setChecked(false);
  stop();
}

void Console::sendCurrent(bool drive, bool lift) {
  const std::int8_t direction = int(held(Qt::Key_Q)) - int(held(Qt::Key_E));
  const int forward = int(held(Qt::Key_W)) - int(held(Qt::Key_S));
  const int left = int(held(Qt::Key_A)) - int(held(Qt::Key_D));
  const double linear = forward * linear_slider_->value() / 100.0;
  const double angular = left * angular_slider_->value() / 100.0;
  QStringList actions;
  if (linear != 0) {
    actions << (forward > 0 ? "前进" : "后退");
  }
  if (angular != 0) {
    actions << (left > 0 ? "左转" : "右转");
  }
  if (direction != 0) {
    actions << (direction > 0 ? "上升" : "下降");
  }
  command_->setText(actions.isEmpty() ? QStringLiteral("停车") : actions.join(" · "));
  if (drive) {
    send_(linear, angular);
  }
  if (lift) {
    send_lift_(direction);
  }
}

void Console::refreshTargets() {
  linear_target_->setText(QString::asprintf("%.2f m/s", linear_slider_->value() / 100.0));
  angular_target_->setText(QString::asprintf("%.2f rad/s", angular_slider_->value() / 100.0));
}

void Console::refreshOdometry() {
  const auto sample = read_();
  const bool fresh = sample && std::chrono::steady_clock::now() - sample->received <= std::chrono::seconds(1);
  const QString status = fresh ? "里程计在线" : (sample ? "里程计未更新" : "等待里程计");
  if (status_->text() != status) {
    status_->setText(status);
    status_->setProperty("background", fresh ? "#e2eee2" : "#f0e9d8");
    update();
  }
  linear_reading_->setText(fresh ? signedSpeed(sample->linear) : QStringLiteral("—"));
  angular_reading_->setText(fresh ? signedSpeed(sample->angular) : QStringLiteral("—"));
  height_reading_->setText(fresh && std::isfinite(sample->height)
                               ? QString::asprintf("%.3f m", sample->height)
                               : QStringLiteral("—"));
}

bool Console::eventFilter(QObject *object, QEvent *event) {
  if ((object == this && event->type() == QEvent::WindowDeactivate) ||
      (object == this && event->type() == QEvent::WindowStateChange && isMinimized())) {
    deactivateControls();
  }
  if (event->type() != QEvent::KeyPress && event->type() != QEvent::KeyRelease) {
    return false;
  }
  const auto *widget = qobject_cast<QWidget *>(object);
  if (!widget || widget->window() != this || !isActiveWindow()) {
    return false;
  }
  auto *key = static_cast<QKeyEvent *>(event);
  const int code = key->key();
  if (code == Qt::Key_Up || code == Qt::Key_Down) {
    if (event->type() == QEvent::KeyPress) {
      linear_slider_->setValue(linear_slider_->value() + (code == Qt::Key_Up ? 5 : -5));
    }
    return true;
  }
  if (code == Qt::Key_Left || code == Qt::Key_Right) {
    if (event->type() == QEvent::KeyPress) {
      angular_slider_->setValue(angular_slider_->value() + (code == Qt::Key_Right ? 10 : -10));
    }
    return true;
  }
  if (!buttons_.count(code)) {
    return false;
  }
  if (!key->isAutoRepeat()) {
    input(code, event->type() == QEvent::KeyPress, true);
  }
  return true;
}

void Console::closeEvent(QCloseEvent *event) {
  deactivateControls();
  QWidget::closeEvent(event);
}

void Console::resizeEvent(QResizeEvent *event) {
  QWidget::resizeEvent(event);
  const QSize design = artwork_.defaultSize();
  const QSize board = design.scaled(size(), Qt::KeepAspectRatio);
  const double scale = double(board.width()) / design.width();
  const QPoint offset((width() - board.width()) / 2, (height() - board.height()) / 2);
  QTransform transform;
  transform.translate(offset.x(), offset.y());
  transform.scale(scale, scale);
  for (const auto &[widget, slot] : controls_) {
    const QRectF bounds = transform.mapRect(slot);
    widget->setGeometry(QRect(bounds.topLeft().toPoint(), bounds.size().toSize()));
    if (auto *label = qobject_cast<QLabel *>(widget)) {
      auto font = label->font();
      font.setPixelSize(qRound(label->property("designPixels").toInt() * scale));
      label->setFont(font);
    }
  }
  const int groove = qMax(2, qRound(6 * scale));
  const int handle = qRound(18 * scale);
  const QString sliderStyle = QStringLiteral(
      "QSlider {background:transparent;}"
      "QSlider::groove:horizontal {height:%1px; background:#dce4d8; border-radius:%2px;}"
      "QSlider::sub-page:horizontal {background:#087b67; border-radius:%2px;}"
      "QSlider::handle:horizontal {width:%3px; margin:-%4px 0; border:%5px solid #087b67;"
      "background:#fffefa; border-radius:%6px;}"
      "QSlider::handle:horizontal:focus {background:#c3e6d5;}")
      .arg(groove).arg(groove / 2).arg(handle - 2 * qRound(3 * scale))
      .arg((handle - groove) / 2).arg(qRound(3 * scale)).arg(handle / 2);
  linear_slider_->setStyleSheet(sliderStyle);
  angular_slider_->setStyleSheet(sliderStyle);
  const auto dpr = devicePixelRatioF();
  background_ = QPixmap(size() * dpr);
  background_.setDevicePixelRatio(dpr);
  background_.fill(QColor("#f3f3ec"));
  QPainter painter(&background_);
  artwork_.render(&painter, "console-shell", QRectF(offset, board));
}

void Console::paintEvent(QPaintEvent *) {
  QPainter painter(this);
  painter.drawPixmap(0, 0, background_);
  painter.setRenderHint(QPainter::Antialiasing);
  const QRect area = status_->geometry();
  painter.setPen(Qt::NoPen);
  painter.setBrush(QColor(status_->property("background").toString()));
  painter.drawRoundedRect(area, area.height() / 2., area.height() / 2.);
  painter.setBrush(status_->text() == "里程计在线" ? QColor("#087b67") : QColor("#976e30"));
  const double r = area.height() * 0.11;
  painter.drawEllipse(QPointF(area.left() + area.width() * 0.13, area.center().y()), r, r);
}

}  // namespace prodev_control_ui
