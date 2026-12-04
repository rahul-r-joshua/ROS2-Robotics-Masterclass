/**
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#include "ros2_learning_services/robot_mode_service.hpp"

namespace ros2_learning_services
{

RobotModeServer::RobotModeServer()
: Node("robot_mode_service_cpp"), current_state_("IDLE")
{
  set_mode_srv_ = this->create_service<example_interfaces::srv::SetBool>(
    "/robot/set_run_mode",
    std::bind(&RobotModeServer::handle_set_run_mode, this, std::placeholders::_1, std::placeholders::_2));

  set_mode_alias_srv_ = this->create_service<example_interfaces::srv::SetBool>(
    "/robot/set_mode",
    std::bind(&RobotModeServer::handle_set_run_mode, this, std::placeholders::_1, std::placeholders::_2));

  pause_srv_ = this->create_service<example_interfaces::srv::Trigger>(
    "/robot/pause_mode",
    std::bind(&RobotModeServer::handle_pause_mode, this, std::placeholders::_1, std::placeholders::_2));

  resume_srv_ = this->create_service<example_interfaces::srv::Trigger>(
    "/robot/resume_mode",
    std::bind(&RobotModeServer::handle_resume_mode, this, std::placeholders::_1, std::placeholders::_2));

  reset_srv_ = this->create_service<example_interfaces::srv::Trigger>(
    "/robot/reset_mode",
    std::bind(&RobotModeServer::handle_reset_mode, this, std::placeholders::_1, std::placeholders::_2));

  RCLCPP_INFO(this->get_logger(), "RobotModeServer (C++) initialized. Current state: [%s]", current_state_.c_str());
}

void RobotModeServer::handle_set_run_mode(
  const std::shared_ptr<example_interfaces::srv::SetBool::Request> request,
  std::shared_ptr<example_interfaces::srv::SetBool::Response> response)
{
  if (request->data) {  // START
    if (current_state_ == "IDLE" || current_state_ == "PAUSED") {
      current_state_ = "RUNNING";
      response->success = true;
      response->message = "Transition successful. State is now [RUNNING].";
      RCLCPP_INFO(this->get_logger(), "%s", response->message.c_str());
    } else if (current_state_ == "RUNNING") {
      response->success = false;
      response->message = "Robot is already in [RUNNING] state.";
      RCLCPP_WARN(this->get_logger(), "\033[1;33m%s\033[0m", response->message.c_str());
    } else {  // STOPPED
      response->success = false;
      response->message = "Cannot transition directly from [STOPPED] to [RUNNING]. Must RESET first.";
      RCLCPP_ERROR(this->get_logger(), "\033[1;31m%s\033[0m", response->message.c_str());
    }
  } else {  // STOP
    if (current_state_ == "STOPPED") {
      response->success = false;
      response->message = "Robot is already in [STOPPED] state.";
      RCLCPP_WARN(this->get_logger(), "\033[1;33m%s\033[0m", response->message.c_str());
    } else {
      current_state_ = "STOPPED";
      response->success = true;
      response->message = "Robot brought to immediate stop. State is now [STOPPED].";
      RCLCPP_INFO(this->get_logger(), "%s", response->message.c_str());
    }
  }
}

void RobotModeServer::handle_pause_mode(
  const std::shared_ptr<example_interfaces::srv::Trigger::Request> /*request*/,
  std::shared_ptr<example_interfaces::srv::Trigger::Response> response)
{
  if (current_state_ == "RUNNING") {
    current_state_ = "PAUSED";
    response->success = true;
    response->message = "Robot mission PAUSED.";
    RCLCPP_INFO(this->get_logger(), "%s", response->message.c_str());
  } else if (current_state_ == "PAUSED") {
    response->success = false;
    response->message = "Robot is already in [PAUSED] state. Use RESUME or START to continue.";
    RCLCPP_WARN(this->get_logger(), "\033[1;33m%s\033[0m", response->message.c_str());
  } else {
    response->success = false;
    response->message = "Cannot PAUSE while in [" + current_state_ + "] state. Robot must be [RUNNING].";
    RCLCPP_WARN(this->get_logger(), "\033[1;33m%s\033[0m", response->message.c_str());
  }
}

void RobotModeServer::handle_resume_mode(
  const std::shared_ptr<example_interfaces::srv::Trigger::Request> /*request*/,
  std::shared_ptr<example_interfaces::srv::Trigger::Response> response)
{
  if (current_state_ == "PAUSED") {
    current_state_ = "RUNNING";
    response->success = true;
    response->message = "Transition successful. State is now [RUNNING].";
    RCLCPP_INFO(this->get_logger(), "%s", response->message.c_str());
  } else if (current_state_ == "RUNNING") {
    response->success = false;
    response->message = "Robot is already in [RUNNING] state.";
    RCLCPP_WARN(this->get_logger(), "\033[1;33m%s\033[0m", response->message.c_str());
  } else {
    response->success = false;
    response->message = "Cannot RESUME from [" + current_state_ + "]. Robot must be in [PAUSED] state.";
    RCLCPP_ERROR(this->get_logger(), "\033[1;31m%s\033[0m", response->message.c_str());
  }
}

void RobotModeServer::handle_reset_mode(
  const std::shared_ptr<example_interfaces::srv::Trigger::Request> /*request*/,
  std::shared_ptr<example_interfaces::srv::Trigger::Response> response)
{
  if (current_state_ == "RUNNING") {
    response->success = false;
    response->message = "Safety violation: Cannot RESET while robot is actively RUNNING! Stop first.";
    RCLCPP_ERROR(this->get_logger(), "\033[1;31m%s\033[0m", response->message.c_str());
  } else {
    current_state_ = "IDLE";
    response->success = true;
    response->message = "Robot state machine RESET to [IDLE].";
    RCLCPP_INFO(this->get_logger(), "%s", response->message.c_str());
  }
}

}  // namespace ros2_learning_services

int main(int argc, char * argv[])
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<ros2_learning_services::RobotModeServer>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
