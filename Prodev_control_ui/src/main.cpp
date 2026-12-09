// SPDX-License-Identifier: GPL-3.0-only
#include "prodev_control_ui/console.hpp"

#include <QApplication>
#include <QTimer>
#include <geometry_msgs/msg/twist.hpp>
#include <nav_msgs/msg/odometry.hpp>
#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/empty.hpp>

#include <csignal>
#include <mutex>
#include <thread>

namespace {
volatile std::sig_atomic_t interrupted = 0;
void requestClose(int) { interrupted = 1; }
}  // namespace

int main(int argc, char **argv) {
  using namespace std::chrono_literals;
  using prodev_control_ui::OdometrySample;
  rclcpp::init(argc, argv, rclcpp::InitOptions(), rclcpp::SignalHandlerOptions::None);
  std::signal(SIGINT, requestClose);
  std::signal(SIGTERM, requestClose);
  QApplication app(argc, argv);
  auto node = std::make_shared<rclcpp::Node>("teleop_ui");
  auto publisher = node->create_publisher<geometry_msgs::msg::Twist>("/cmd_vel", rclcpp::QoS(1));
  auto jump_publisher = node->create_publisher<std_msgs::msg::Empty>(
      "/cmd_jump", rclcpp::QoS(1).reliable().durability_volatile());
  std::mutex odom_mutex;
  std::optional<OdometrySample> latest;
  auto subscription = node->create_subscription<nav_msgs::msg::Odometry>(
      "/odom", rclcpp::SensorDataQoS().keep_last(1),
      [&](nav_msgs::msg::Odometry::ConstSharedPtr message) {
        const auto &twist = message->twist.twist;
        std::lock_guard<std::mutex> lock(odom_mutex);
        latest = OdometrySample{twist.linear.x, twist.angular.z, std::chrono::steady_clock::now()};
      });
  prodev_control_ui::Console window(
      [&](double forward, double turn) {
        geometry_msgs::msg::Twist message;
        message.linear.x = forward;
        message.angular.z = turn;
        publisher->publish(message);
      },
      [jump_publisher] { jump_publisher->publish(std_msgs::msg::Empty{}); },
      [&] {
        std::lock_guard<std::mutex> lock(odom_mutex);
        return latest;
      });
  rclcpp::executors::SingleThreadedExecutor executor;
  executor.add_node(node);
  std::thread ros_thread([&executor] { executor.spin(); });
  QTimer signal_timer;
  QObject::connect(&signal_timer, &QTimer::timeout, &window, [&window] {
    if (interrupted) {
      window.close();
    }
  });
  signal_timer.start(50);
  window.show();
  const int result = app.exec();
  // Give the final stop command a bounded opportunity to reach matched subscribers.
  try {
    publisher->wait_for_all_acked(200ms);
  } catch (const rclcpp::exceptions::RCLError &error) {
    RCLCPP_WARN(node->get_logger(), "Could not confirm final command delivery: %s", error.what());
  }
  rclcpp::shutdown();
  ros_thread.join();
  return result;
}
