/**
 * Solution to Lesson 10 Capstone Challenge:
 * Autonomous Safety Watchdog Node (C++).
 * Monitors /robot/status telemetry and triggers emergency stop
 * if battery drops below safety threshold (e.g. 20%) or anomalous state occurs.
 *
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#include "ros2_learning_capstone/safety_watchdog_node.hpp"

using namespace std::chrono_literals;

namespace ros2_learning_capstone
{

CapstoneSafetyWatchdog::CapstoneSafetyWatchdog(
  double critical_battery,
  const rclcpp::NodeOptions & options)
: Node("capstone_safety_watchdog", options), estop_sent_(false)
{
  this->declare_parameter<double>("critical_battery", critical_battery);
  critical_battery_ = this->get_parameter("critical_battery").as_double();

  rclcpp::QoS status_qos(1);
  status_qos.transient_local().reliable();
  sub_ = this->create_subscription<ros2_learning_interfaces::msg::RobotStatus>(
    "/robot/status", status_qos,
    std::bind(&CapstoneSafetyWatchdog::status_callback, this, std::placeholders::_1));

  cli_estop_ = this->create_client<ros2_learning_interfaces::srv::SetRobotMode>("/robot/set_mode");

  RCLCPP_INFO(
    this->get_logger(),
    "Safety Watchdog (C++) active. Critical battery threshold: %.1f%%",
    critical_battery_);
}

void CapstoneSafetyWatchdog::status_callback(const ros2_learning_interfaces::msg::RobotStatus::SharedPtr msg)
{
  if (!msg->emergency_stop && msg->battery_percentage > critical_battery_) {
    estop_sent_ = false;
  }
  if (msg->battery_percentage <= critical_battery_ && !estop_sent_ && !msg->emergency_stop) {
    RCLCPP_ERROR(
      this->get_logger(),
      "[WATCHDOG] Battery critically low (%.1f%%)! Enforcing EMERGENCY STOP!",
      msg->battery_percentage);
    trigger_estop();
  }
}

void CapstoneSafetyWatchdog::trigger_estop()
{
  if (!cli_estop_->service_is_ready()) {
    return;
  }

  auto req = std::make_shared<ros2_learning_interfaces::srv::SetRobotMode::Request>();
  req->mode = "EMERGENCY_STOP";
  estop_sent_ = true;

  cli_estop_->async_send_request(
    req,
    [this](rclcpp::Client<ros2_learning_interfaces::srv::SetRobotMode>::SharedFuture future) {
      auto res = future.get();
      if (res && res->success) {
        RCLCPP_WARN(this->get_logger(), "[WATCHDOG CONFIRMED] Robot halted: %s", res->message.c_str());
      } else {
        estop_sent_ = false;
      }
    });
}

}  // namespace ros2_learning_capstone

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<ros2_learning_capstone::CapstoneSafetyWatchdog>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
