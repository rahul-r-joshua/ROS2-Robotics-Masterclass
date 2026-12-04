/**
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#include <algorithm>
#include <cctype>
#include <chrono>
#include <iostream>
#include "ros2_learning_services/robot_mode_client.hpp"

using namespace std::chrono_literals;

namespace ros2_learning_services
{

RobotModeClient::RobotModeClient()
: Node("robot_mode_client_cpp")
{
  set_mode_cli_ = this->create_client<example_interfaces::srv::SetBool>("/robot/set_run_mode");
  pause_cli_ = this->create_client<example_interfaces::srv::Trigger>("/robot/pause_mode");
  resume_cli_ = this->create_client<example_interfaces::srv::Trigger>("/robot/resume_mode");
  reset_cli_ = this->create_client<example_interfaces::srv::Trigger>("/robot/reset_mode");
}

bool RobotModeClient::send_command(const std::string & command_in)
{
  std::string command = command_in;
  std::transform(command.begin(), command.end(), command.begin(),
    [](unsigned char c) { return static_cast<char>(std::toupper(c)); });

  RCLCPP_INFO(this->get_logger(), "Sending command (C++): %s", command.c_str());

  if (command == "START" || command == "STOP") {
    if (!set_mode_cli_->wait_for_service(2s)) {
      RCLCPP_ERROR(this->get_logger(), "Service /robot/set_run_mode not available.");
      return false;
    }
    auto req = std::make_shared<example_interfaces::srv::SetBool::Request>();
    req->data = (command == "START");
    auto future = set_mode_cli_->async_send_request(req);
    if (rclcpp::spin_until_future_complete(this->get_node_base_interface(), future) ==
      rclcpp::FutureReturnCode::SUCCESS)
    {
      auto res = future.get();
      RCLCPP_INFO(this->get_logger(), "[RESPONSE] Success: %s | Message: %s",
        res->success ? "True" : "False", res->message.c_str());
      return res->success;
    }
  } else {
    rclcpp::Client<example_interfaces::srv::Trigger>::SharedPtr cli;
    if (command == "PAUSE") cli = pause_cli_;
    else if (command == "RESUME") cli = resume_cli_;
    else if (command == "RESET") cli = reset_cli_;
    else {
      RCLCPP_ERROR(this->get_logger(), "Unknown command: %s", command.c_str());
      return false;
    }

    if (!cli->wait_for_service(2s)) {
      RCLCPP_ERROR(this->get_logger(), "Service not available for command: %s", command.c_str());
      return false;
    }
    auto req = std::make_shared<example_interfaces::srv::Trigger::Request>();
    auto future = cli->async_send_request(req);
    if (rclcpp::spin_until_future_complete(this->get_node_base_interface(), future) ==
      rclcpp::FutureReturnCode::SUCCESS)
    {
      auto res = future.get();
      RCLCPP_INFO(this->get_logger(), "[RESPONSE] Success: %s | Message: %s",
        res->success ? "True" : "False", res->message.c_str());
      return res->success;
    }
  }
  return false;
}

}  // namespace ros2_learning_services

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  std::string command = (argc >= 2) ? argv[1] : "START";
  auto client = std::make_shared<ros2_learning_services::RobotModeClient>();
  bool ok = client->send_command(command);
  rclcpp::shutdown();
  return ok ? 0 : 1;
}
