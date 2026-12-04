/**
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#pragma once

#include <chrono>
#include <memory>
#include <string>

#include "rclcpp/rclcpp.hpp"
#include "ros2_learning_interfaces/srv/set_robot_mode.hpp"

namespace ros2_learning_capstone
{

class EmergencyStopClient : public rclcpp::Node
{
public:
  explicit EmergencyStopClient(const rclcpp::NodeOptions & options = rclcpp::NodeOptions());
  virtual ~EmergencyStopClient() = default;

  void trigger(const std::string & mode = "EMERGENCY_STOP");

private:
  rclcpp::Client<ros2_learning_interfaces::srv::SetRobotMode>::SharedPtr client_;
};

}  // namespace ros2_learning_capstone
