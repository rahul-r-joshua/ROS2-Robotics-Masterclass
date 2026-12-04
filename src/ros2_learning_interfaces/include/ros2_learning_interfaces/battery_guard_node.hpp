/**
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#pragma once

#include <chrono>
#include <memory>
#include "rclcpp/rclcpp.hpp"
#include "ros2_learning_interfaces/msg/robot_status.hpp"
#include "ros2_learning_interfaces/srv/set_robot_mode.hpp"

namespace ros2_learning_interfaces
{

class BatteryGuardNode : public rclcpp::Node
{
public:
  explicit BatteryGuardNode(
    double threshold = 15.0,
    const rclcpp::NodeOptions & options = rclcpp::NodeOptions());
  virtual ~BatteryGuardNode() = default;

private:
  void status_callback(const ros2_learning_interfaces::msg::RobotStatus::SharedPtr msg);
  void request_charge_mode();

  double threshold_;
  bool charge_requested_;
  rclcpp::Subscription<ros2_learning_interfaces::msg::RobotStatus>::SharedPtr sub_;
  rclcpp::Client<ros2_learning_interfaces::srv::SetRobotMode>::SharedPtr client_;
};

}  // namespace ros2_learning_interfaces
