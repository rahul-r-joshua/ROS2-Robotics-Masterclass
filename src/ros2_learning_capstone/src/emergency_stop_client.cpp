/**
 * Lesson 10 Capstone: Emergency Stop & Recovery Client Utility (C++)
 * Calls /robot/set_mode with EMERGENCY_STOP or RESET to manage robot safety.
 *
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#include "ros2_learning_capstone/emergency_stop_client.hpp"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <memory>
#include <string>

using namespace std::chrono_literals;

namespace ros2_learning_capstone
{

EmergencyStopClient::EmergencyStopClient(const rclcpp::NodeOptions & options)
: Node("emergency_stop_client", options)
{
  client_ = this->create_client<ros2_learning_interfaces::srv::SetRobotMode>("/robot/set_mode");
}

void EmergencyStopClient::trigger(const std::string & mode)
{
  if (!client_->wait_for_service(2s)) {
    RCLCPP_ERROR(this->get_logger(), "Robot mode service /robot/set_mode not reachable!");
    return;
  }

  auto request = std::make_shared<ros2_learning_interfaces::srv::SetRobotMode::Request>();
  request->mode = mode;

  auto future = client_->async_send_request(request);
  if (rclcpp::spin_until_future_complete(this->get_node_base_interface(), future, 5s) ==
    rclcpp::FutureReturnCode::SUCCESS)
  {
    auto response = future.get();
    if (response->success) {
      std::string upper_mode = mode;
      std::transform(upper_mode.begin(), upper_mode.end(), upper_mode.begin(),
        [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
      if (upper_mode == "EMERGENCY_STOP") {
        RCLCPP_ERROR(this->get_logger(), "[E-STOP TRIGGERED] %s", response->message.c_str());
      } else {
        RCLCPP_INFO(this->get_logger(), "[SUCCESS] %s", response->message.c_str());
      }
    } else {
      RCLCPP_WARN(this->get_logger(), "[COMMAND REJECTED] %s", response->message.c_str());
    }
  } else {
    RCLCPP_ERROR(this->get_logger(), "Failed to receive response from /robot/set_mode");
  }
}

}  // namespace ros2_learning_capstone

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto client = std::make_shared<ros2_learning_capstone::EmergencyStopClient>();
  std::string cmd = (argc > 1) ? argv[1] : "EMERGENCY_STOP";
  client->trigger(cmd);
  rclcpp::shutdown();
  return 0;
}
