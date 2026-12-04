/**
 * Lesson 09: Lifecycle Manager Node (C++)
 * Programmatically orchestrates the lifecycle state machine of 'lifecycle_sensor_node'
 * via standard ROS 2 lifecycle services:
 * - configure (transition id: 1)
 * - activate  (transition id: 3)
 * - deactivate (transition id: 4)
 * - cleanup   (transition id: 2)
 *
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#include <thread>
#include "ros2_learning_lifecycle/lifecycle_manager_node.hpp"

using namespace std::chrono_literals;

namespace ros2_learning_lifecycle
{

LifecycleManagerNode::LifecycleManagerNode(
  const std::string & target_node,
  const rclcpp::NodeOptions & options)
: Node("lifecycle_manager_node", options), target_(target_node)
{
  change_state_cli_ = this->create_client<lifecycle_msgs::srv::ChangeState>(
    "/" + target_ + "/change_state");
  get_state_cli_ = this->create_client<lifecycle_msgs::srv::GetState>(
    "/" + target_ + "/get_state");

  RCLCPP_INFO(this->get_logger(), "LifecycleManagerNode (C++) initialized targeting '/%s'.", target_.c_str());
}

bool LifecycleManagerNode::wait_for_services(std::chrono::seconds timeout)
{
  if (!change_state_cli_->wait_for_service(timeout)) {
    RCLCPP_ERROR(this->get_logger(), "Service /%s/change_state unavailable!", target_.c_str());
    return false;
  }
  if (!get_state_cli_->wait_for_service(timeout)) {
    RCLCPP_ERROR(this->get_logger(), "Service /%s/get_state unavailable!", target_.c_str());
    return false;
  }
  return true;
}

std::string LifecycleManagerNode::get_current_state()
{
  auto req = std::make_shared<lifecycle_msgs::srv::GetState::Request>();
  auto future = get_state_cli_->async_send_request(req);
  if (rclcpp::spin_until_future_complete(this->get_node_base_interface(), future) ==
    rclcpp::FutureReturnCode::SUCCESS)
  {
    return future.get()->current_state.label;
  }
  return "UNKNOWN";
}

bool LifecycleManagerNode::trigger_transition(uint8_t transition_id, const std::string & label)
{
  RCLCPP_INFO(this->get_logger(), "Triggering transition '%s' (id=%u)...", label.c_str(), transition_id);
  auto req = std::make_shared<lifecycle_msgs::srv::ChangeState::Request>();
  req->transition.id = transition_id;

  auto future = change_state_cli_->async_send_request(req);
  if (rclcpp::spin_until_future_complete(this->get_node_base_interface(), future) ==
    rclcpp::FutureReturnCode::SUCCESS)
  {
    auto res = future.get();
    if (res->success) {
      RCLCPP_INFO(
        this->get_logger(),
        "[SUCCESS] Node '%s' is now [%s].",
        target_.c_str(),
        get_current_state().c_str());
      return true;
    }
  }
  RCLCPP_ERROR(this->get_logger(), "[FAILED] Transition '%s' rejected!", label.c_str());
  return false;
}

void LifecycleManagerNode::run_managed_lifecycle_demo()
{
  RCLCPP_INFO(this->get_logger(), "==================================================");
  RCLCPP_INFO(this->get_logger(), "Beginning Automated Lifecycle Demonstration (C++)");
  RCLCPP_INFO(this->get_logger(), "Initial State: [%s]", get_current_state().c_str());
  RCLCPP_INFO(this->get_logger(), "==================================================");

  // 1. Configure
  std::this_thread::sleep_for(1s);
  trigger_transition(lifecycle_msgs::msg::Transition::TRANSITION_CONFIGURE, "CONFIGURE");

  // 2. Activate
  std::this_thread::sleep_for(1s);
  trigger_transition(lifecycle_msgs::msg::Transition::TRANSITION_ACTIVATE, "ACTIVATE");

  // Let it publish actively for 4 seconds
  RCLCPP_INFO(this->get_logger(), "Sensor is ACTIVE. Gathering telemetry for 4 seconds...");
  std::this_thread::sleep_for(4s);

  // 3. Deactivate
  trigger_transition(lifecycle_msgs::msg::Transition::TRANSITION_DEACTIVATE, "DEACTIVATE");
  RCLCPP_INFO(this->get_logger(), "Sensor is INACTIVE. Telemetry paused for 2 seconds...");
  std::this_thread::sleep_for(2s);

  // 4. Cleanup
  trigger_transition(lifecycle_msgs::msg::Transition::TRANSITION_CLEANUP, "CLEANUP");
  RCLCPP_INFO(this->get_logger(), "Demo finished. Sensor reset to UNCONFIGURED.");
}

}  // namespace ros2_learning_lifecycle

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto manager = std::make_shared<ros2_learning_lifecycle::LifecycleManagerNode>();
  if (manager->wait_for_services()) {
    manager->run_managed_lifecycle_demo();
  }
  rclcpp::shutdown();
  return 0;
}
