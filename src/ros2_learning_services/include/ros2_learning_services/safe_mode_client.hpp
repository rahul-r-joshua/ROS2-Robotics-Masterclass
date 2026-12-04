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
#include "example_interfaces/srv/set_bool.hpp"
#include "example_interfaces/srv/trigger.hpp"

namespace ros2_learning_services
{

class SafeModeSequenceClient : public rclcpp::Node
{
public:
  SafeModeSequenceClient();
  bool wait_for_all_services(std::chrono::seconds timeout = std::chrono::seconds(3));
  void run_sequence();

private:
  rclcpp::Client<example_interfaces::srv::SetBool>::SharedPtr cli_set_mode_;
  rclcpp::Client<example_interfaces::srv::Trigger>::SharedPtr cli_pause_;
  rclcpp::Client<example_interfaces::srv::Trigger>::SharedPtr cli_resume_;
  rclcpp::Client<example_interfaces::srv::Trigger>::SharedPtr cli_reset_;
};

}  // namespace ros2_learning_services
