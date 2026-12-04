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

class LifecycleManagerNode : public rclcpp::Node
{
public:
  explicit LifecycleManagerNode(
    const std::string & target_node = "lifecycle_sensor_node",
    const rclcpp::NodeOptions & options = rclcpp::NodeOptions());
  virtual ~LifecycleManagerNode() = default;

  bool wait_for_services(std::chrono::seconds timeout = std::chrono::seconds(5));
  std::string get_current_state();
  bool trigger_transition(uint8_t transition_id, const std::string & label);
  void run_managed_lifecycle_demo();

private:
  std::string target_;
  rclcpp::Client<lifecycle_msgs::srv::ChangeState>::SharedPtr change_state_cli_;
  rclcpp::Client<lifecycle_msgs::srv::GetState>::SharedPtr get_state_cli_;
};

}  // namespace ros2_learning_lifecycle
