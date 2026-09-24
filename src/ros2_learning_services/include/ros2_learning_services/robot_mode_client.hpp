#pragma once

#include <memory>
#include <string>
#include "rclcpp/rclcpp.hpp"
#include "example_interfaces/srv/set_bool.hpp"
#include "example_interfaces/srv/trigger.hpp"

namespace ros2_learning_services
{

class RobotModeClient : public rclcpp::Node
{
public:
  RobotModeClient();
  bool send_command(const std::string & command);

private:
  rclcpp::Client<example_interfaces::srv::SetBool>::SharedPtr set_mode_cli_;
  rclcpp::Client<example_interfaces::srv::Trigger>::SharedPtr pause_cli_;
  rclcpp::Client<example_interfaces::srv::Trigger>::SharedPtr resume_cli_;
  rclcpp::Client<example_interfaces::srv::Trigger>::SharedPtr reset_cli_;
};

}  // namespace ros2_learning_services
