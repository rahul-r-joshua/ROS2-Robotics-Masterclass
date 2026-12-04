/**
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#pragma once

#include <memory>
#include "rclcpp/rclcpp.hpp"
#include "example_interfaces/srv/set_bool.hpp"

namespace ros2_learning_services
{

class SetBoolServer : public rclcpp::Node
{
public:
  SetBoolServer();

private:
  void handle_set_run_mode(
    const std::shared_ptr<example_interfaces::srv::SetBool::Request> request,
    std::shared_ptr<example_interfaces::srv::SetBool::Response> response);

  bool is_run_mode_enabled_;
  rclcpp::Service<example_interfaces::srv::SetBool>::SharedPtr service_;
  rclcpp::Service<example_interfaces::srv::SetBool>::SharedPtr service_alias_;
};

}  // namespace ros2_learning_services
