/**
 * Solution to Lesson 08 Challenge:
 * Battery Guard Node (C++).
 * Subscribes to '/robot/status', and automatically invokes '/robot/set_custom_mode'
 * to switch to 'CHARGING' when battery drops below 15.0%.
 *
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#include "ros2_learning_interfaces/battery_guard_node.hpp"

namespace ros2_learning_interfaces
{

BatteryGuardNode::BatteryGuardNode(double threshold, const rclcpp::NodeOptions & options)
: Node("battery_guard_node", options), threshold_(threshold), charge_requested_(false)
{
  sub_ = this->create_subscription<ros2_learning_interfaces::msg::RobotStatus>(
    "/robot/status", 10,
    std::bind(&BatteryGuardNode::status_callback, this, std::placeholders::_1));

  client_ = this->create_client<ros2_learning_interfaces::srv::SetRobotMode>(
    "/robot/set_custom_mode");

  RCLCPP_INFO(this->get_logger(), "BatteryGuardNode active (C++). Monitoring threshold: %.1f%%", threshold_);
}

void BatteryGuardNode::status_callback(const ros2_learning_interfaces::msg::RobotStatus::SharedPtr msg)
{
  if (msg->battery_percentage <= threshold_ && !charge_requested_) {
    RCLCPP_WARN(
      this->get_logger(),
      "Battery level critically low (%.1f%%)! Requesting CHARGING mode...",
      msg->battery_percentage);
    request_charge_mode();
  }
}

void BatteryGuardNode::request_charge_mode()
{
  if (!client_->service_is_ready()) {
    RCLCPP_ERROR(this->get_logger(), "Mode service not available to trigger charging!");
    return;
  }

  auto request = std::make_shared<ros2_learning_interfaces::srv::SetRobotMode::Request>();
  request->mode = "CHARGING";
  charge_requested_ = true;

  client_->async_send_request(
    request,
    [this](rclcpp::Client<ros2_learning_interfaces::srv::SetRobotMode>::SharedFuture future) {
      auto response = future.get();
      if (response && response->success) {
        RCLCPP_INFO(this->get_logger(), "Mode change confirmed: %s", response->message.c_str());
      } else {
        charge_requested_ = false;
        RCLCPP_ERROR(this->get_logger(), "Failed to transition robot into CHARGING mode!");
      }
    });
}

}  // namespace ros2_learning_interfaces

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<ros2_learning_interfaces::BatteryGuardNode>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
