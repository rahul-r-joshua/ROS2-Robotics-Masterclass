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
#include "lifecycle_msgs/srv/change_state.hpp"
#include "lifecycle_msgs/srv/get_state.hpp"
#include "lifecycle_msgs/msg/transition.hpp"

namespace ros2_learning_lifecycle
{

class AutomatedLifecycleWatchdog : public rclcpp::Node
{
public:
  explicit AutomatedLifecycleWatchdog(
    const std::string & target = "lifecycle_sensor_node",
    const rclcpp::NodeOptions & options = rclcpp::NodeOptions());
  virtual ~AutomatedLifecycleWatchdog() = default;

  bool transition_to(uint8_t transition_id);
  std::string get_state();
  void execute_managed_session(double active_duration_sec = 3.0);

private:
  std::string target_;
  rclcpp::Client<lifecycle_msgs::srv::ChangeState>::SharedPtr cli_change_;
  rclcpp::Client<lifecycle_msgs::srv::GetState>::SharedPtr cli_get_;
};

}  // namespace ros2_learning_lifecycle
