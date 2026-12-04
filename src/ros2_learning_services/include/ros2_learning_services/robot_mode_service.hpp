/**
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#pragma once

#include <memory>
#include <string>
#include "rclcpp/rclcpp.hpp"
#include "example_interfaces/srv/set_bool.hpp"
#include "example_interfaces/srv/trigger.hpp"

namespace ros2_learning_services
{

class RobotModeServer : public rclcpp::Node
{
public:
  RobotModeServer();

private:
  void handle_set_run_mode(
    const std::shared_ptr<example_interfaces::srv::SetBool::Request> request,
    std::shared_ptr<example_interfaces::srv::SetBool::Response> response);

  void handle_pause_mode(
    const std::shared_ptr<example_interfaces::srv::Trigger::Request> request,
    std::shared_ptr<example_interfaces::srv::Trigger::Response> response);

  void handle_resume_mode(
    const std::shared_ptr<example_interfaces::srv::Trigger::Request> request,
    std::shared_ptr<example_interfaces::srv::Trigger::Response> response);

  void handle_reset_mode(
    const std::shared_ptr<example_interfaces::srv::Trigger::Request> request,
    std::shared_ptr<example_interfaces::srv::Trigger::Response> response);

  rclcpp::Service<example_interfaces::srv::SetBool>::SharedPtr set_mode_srv_;
  rclcpp::Service<example_interfaces::srv::SetBool>::SharedPtr set_mode_alias_srv_;
  rclcpp::Service<example_interfaces::srv::Trigger>::SharedPtr pause_srv_;
  rclcpp::Service<example_interfaces::srv::Trigger>::SharedPtr resume_srv_;
  rclcpp::Service<example_interfaces::srv::Trigger>::SharedPtr reset_srv_;
  std::string current_state_;
};

}  // namespace ros2_learning_services
