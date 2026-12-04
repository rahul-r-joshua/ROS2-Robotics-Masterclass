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

namespace ros2_learning_capstone
{

class CapstoneSafetyWatchdog : public rclcpp::Node
{
public:
  explicit CapstoneSafetyWatchdog(
    double critical_battery = 20.0,
    const rclcpp::NodeOptions & options = rclcpp::NodeOptions());
  virtual ~CapstoneSafetyWatchdog() = default;

private:
  void status_callback(const ros2_learning_interfaces::msg::RobotStatus::SharedPtr msg);
  void trigger_estop();

  double critical_battery_;
  bool estop_sent_;
  rclcpp::Subscription<ros2_learning_interfaces::msg::RobotStatus>::SharedPtr sub_;
  rclcpp::Client<ros2_learning_interfaces::srv::SetRobotMode>::SharedPtr cli_estop_;
};

}  // namespace ros2_learning_capstone
