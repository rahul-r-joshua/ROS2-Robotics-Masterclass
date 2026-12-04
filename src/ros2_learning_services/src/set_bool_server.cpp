/**
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#include "ros2_learning_services/set_bool_server.hpp"

namespace ros2_learning_services
{

SetBoolServer::SetBoolServer()
: Node("set_bool_server_cpp"), is_run_mode_enabled_(false)
{
  service_ = this->create_service<example_interfaces::srv::SetBool>(
    "/robot/set_run_mode",
    std::bind(&SetBoolServer::handle_set_run_mode, this,
      std::placeholders::_1, std::placeholders::_2));

  service_alias_ = this->create_service<example_interfaces::srv::SetBool>(
    "/robot/set_mode",
    std::bind(&SetBoolServer::handle_set_run_mode, this,
      std::placeholders::_1, std::placeholders::_2));

  RCLCPP_INFO(this->get_logger(),
    "SetBoolServer online (C++). Exposing services: '/robot/set_run_mode' & '/robot/set_mode'");
  RCLCPP_INFO(this->get_logger(),
    "Initial run mode state: %s", is_run_mode_enabled_ ? "true" : "false");
}

void SetBoolServer::handle_set_run_mode(
  const std::shared_ptr<example_interfaces::srv::SetBool::Request> request,
  std::shared_ptr<example_interfaces::srv::SetBool::Response> response)
{
  is_run_mode_enabled_ = request->data;
  response->success = true;

  if (is_run_mode_enabled_) {
    response->message = "Run mode ENABLED (data=True). Motors energized and ready for motion.";
    RCLCPP_INFO(this->get_logger(), "[SERVICE CALL] Received data=True -> Run mode ENABLED.");
  } else {
    response->message = "Run mode DISABLED (data=False). Motors placed into safe standby.";
    RCLCPP_INFO(this->get_logger(), "[SERVICE CALL] Received data=False -> Run mode DISABLED.");
  }
}

}  // namespace ros2_learning_services

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<ros2_learning_services::SetBoolServer>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
