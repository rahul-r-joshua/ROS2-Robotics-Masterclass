/**
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#include "ros2_learning_services/safe_mode_client.hpp"

using namespace std::chrono_literals;

namespace ros2_learning_services
{

SafeModeSequenceClient::SafeModeSequenceClient()
: Node("safe_mode_sequence_client")
{
  cli_set_mode_ = this->create_client<example_interfaces::srv::SetBool>("/robot/set_run_mode");
  cli_pause_ = this->create_client<example_interfaces::srv::Trigger>("/robot/pause_mode");
  cli_resume_ = this->create_client<example_interfaces::srv::Trigger>("/robot/resume_mode");
  cli_reset_ = this->create_client<example_interfaces::srv::Trigger>("/robot/reset_mode");
}

bool SafeModeSequenceClient::wait_for_all_services(std::chrono::seconds timeout)
{
  if (!cli_set_mode_->wait_for_service(timeout)) return false;
  if (!cli_pause_->wait_for_service(timeout)) return false;
  if (!cli_resume_->wait_for_service(timeout)) return false;
  if (!cli_reset_->wait_for_service(timeout)) return false;
  return true;
}

void SafeModeSequenceClient::run_sequence()
{
  RCLCPP_INFO(this->get_logger(), "Starting automated state machine verification sequence (C++)...");

  // Step 1: RESET
  RCLCPP_INFO(this->get_logger(), "--> Step 1: Sending RESET...");
  auto req_reset = std::make_shared<example_interfaces::srv::Trigger::Request>();
  auto fut_reset = cli_reset_->async_send_request(req_reset);
  if (rclcpp::spin_until_future_complete(this->get_node_base_interface(), fut_reset) == rclcpp::FutureReturnCode::SUCCESS) {
    RCLCPP_INFO(this->get_logger(), "    Result: %s", fut_reset.get()->message.c_str());
  } else {
    RCLCPP_ERROR(this->get_logger(), "    RESET service call failed.");
    return;
  }

  // Step 2: START
  RCLCPP_INFO(this->get_logger(), "--> Step 2: Sending START (True)...");
  auto req_start = std::make_shared<example_interfaces::srv::SetBool::Request>();
  req_start->data = true;
  auto fut_start = cli_set_mode_->async_send_request(req_start);
  if (rclcpp::spin_until_future_complete(this->get_node_base_interface(), fut_start) == rclcpp::FutureReturnCode::SUCCESS) {
    RCLCPP_INFO(this->get_logger(), "    Result: %s", fut_start.get()->message.c_str());
  } else {
    RCLCPP_ERROR(this->get_logger(), "    START service call failed.");
    return;
  }

  // Step 3: PAUSE
  RCLCPP_INFO(this->get_logger(), "--> Step 3: Sending PAUSE...");
  auto req_pause = std::make_shared<example_interfaces::srv::Trigger::Request>();
  auto fut_pause = cli_pause_->async_send_request(req_pause);
  if (rclcpp::spin_until_future_complete(this->get_node_base_interface(), fut_pause) == rclcpp::FutureReturnCode::SUCCESS) {
    RCLCPP_INFO(this->get_logger(), "    Result: %s", fut_pause.get()->message.c_str());
  } else {
    RCLCPP_ERROR(this->get_logger(), "    PAUSE service call failed.");
    return;
  }

  // Step 4: RESUME
  RCLCPP_INFO(this->get_logger(), "--> Step 4: Sending RESUME...");
  auto req_resume = std::make_shared<example_interfaces::srv::Trigger::Request>();
  auto fut_resume = cli_resume_->async_send_request(req_resume);
  if (rclcpp::spin_until_future_complete(this->get_node_base_interface(), fut_resume) == rclcpp::FutureReturnCode::SUCCESS) {
    RCLCPP_INFO(this->get_logger(), "    Result: %s", fut_resume.get()->message.c_str());
  } else {
    RCLCPP_ERROR(this->get_logger(), "    RESUME service call failed.");
    return;
  }

  // Step 5: STOP
  RCLCPP_INFO(this->get_logger(), "--> Step 5: Sending STOP (False)...");
  auto req_stop = std::make_shared<example_interfaces::srv::SetBool::Request>();
  req_stop->data = false;
  auto fut_stop = cli_set_mode_->async_send_request(req_stop);
  if (rclcpp::spin_until_future_complete(this->get_node_base_interface(), fut_stop) == rclcpp::FutureReturnCode::SUCCESS) {
    RCLCPP_INFO(this->get_logger(), "    Result: %s", fut_stop.get()->message.c_str());
  } else {
    RCLCPP_ERROR(this->get_logger(), "    STOP service call failed.");
    return;
  }

  // Step 6: Test Invalid Direct START from STOPPED
  RCLCPP_INFO(this->get_logger(), "--> Step 6: Testing defensive error handling (START from STOPPED)...");
  auto req_invalid = std::make_shared<example_interfaces::srv::SetBool::Request>();
  req_invalid->data = true;
  auto fut_invalid = cli_set_mode_->async_send_request(req_invalid);
  if (rclcpp::spin_until_future_complete(this->get_node_base_interface(), fut_invalid) == rclcpp::FutureReturnCode::SUCCESS) {
    auto res = fut_invalid.get();
    if (!res->success) {
      RCLCPP_INFO(this->get_logger(), "    [PASSED] Server correctly rejected invalid transition: %s", res->message.c_str());
    } else {
      RCLCPP_ERROR(this->get_logger(), "    [FAILED] Server erroneously accepted invalid transition!");
    }
  } else {
    RCLCPP_ERROR(this->get_logger(), "    Invalid transition test service call failed.");
  }
}

}  // namespace ros2_learning_services

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<ros2_learning_services::SafeModeSequenceClient>();
  if (node->wait_for_all_services()) {
    node->run_sequence();
  } else {
    RCLCPP_ERROR(node->get_logger(), "Services not available after timeout.");
  }
  rclcpp::shutdown();
  return 0;
}
