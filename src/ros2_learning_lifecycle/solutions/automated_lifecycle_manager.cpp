/**
 * Solution to Lesson 09 Challenge:
 * Automated Lifecycle Watchdog Manager (C++).
 * Configures and activates a target lifecycle node, monitors its state,
 * and handles clean deactivation and cleanup upon completion.
 *
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#include <thread>
#include "ros2_learning_lifecycle/automated_lifecycle_manager.hpp"

using namespace std::chrono_literals;

namespace ros2_learning_lifecycle
{

AutomatedLifecycleWatchdog::AutomatedLifecycleWatchdog(
  const std::string & target,
  const rclcpp::NodeOptions & options)
: Node("automated_lifecycle_watchdog", options), target_(target)
{
  cli_change_ = this->create_client<lifecycle_msgs::srv::ChangeState>(
    "/" + target_ + "/change_state");
  cli_get_ = this->create_client<lifecycle_msgs::srv::GetState>(
    "/" + target_ + "/get_state");
}

bool AutomatedLifecycleWatchdog::transition_to(uint8_t transition_id)
{
  auto req = std::make_shared<lifecycle_msgs::srv::ChangeState::Request>();
  req->transition.id = transition_id;
  auto future = cli_change_->async_send_request(req);
  if (rclcpp::spin_until_future_complete(this->get_node_base_interface(), future) ==
    rclcpp::FutureReturnCode::SUCCESS)
  {
    return future.get()->success;
  }
  return false;
}

std::string AutomatedLifecycleWatchdog::get_state()
{
  auto req = std::make_shared<lifecycle_msgs::srv::GetState::Request>();
  auto future = cli_get_->async_send_request(req);
  if (rclcpp::spin_until_future_complete(this->get_node_base_interface(), future) ==
    rclcpp::FutureReturnCode::SUCCESS)
  {
    return future.get()->current_state.label;
  }
  return "UNKNOWN";
}

void AutomatedLifecycleWatchdog::execute_managed_session(double active_duration_sec)
{
  RCLCPP_INFO(this->get_logger(), "Connecting to /%s...", target_.c_str());
  if (!cli_change_->wait_for_service(5s) || !cli_get_->wait_for_service(5s)) {
    RCLCPP_ERROR(this->get_logger(), "Lifecycle services unavailable for /%s!", target_.c_str());
    return;
  }

  RCLCPP_INFO(this->get_logger(), "1. Configuring node (Current: %s)...", get_state().c_str());
  if (!transition_to(lifecycle_msgs::msg::Transition::TRANSITION_CONFIGURE)) {
    RCLCPP_ERROR(this->get_logger(), "Configuration failed!");
    return;
  }

  RCLCPP_INFO(this->get_logger(), "2. Activating node (Current: %s)...", get_state().c_str());
  if (!transition_to(lifecycle_msgs::msg::Transition::TRANSITION_ACTIVATE)) {
    RCLCPP_ERROR(this->get_logger(), "Activation failed!");
    return;
  }

  RCLCPP_INFO(
    this->get_logger(),
    "3. Node is ACTIVE. Running watchdog supervision for %.1fs...",
    active_duration_sec);
  std::this_thread::sleep_for(std::chrono::duration<double>(active_duration_sec));

  RCLCPP_INFO(this->get_logger(), "4. Gracefully deactivating...");
  transition_to(lifecycle_msgs::msg::Transition::TRANSITION_DEACTIVATE);

  RCLCPP_INFO(this->get_logger(), "5. Cleaning up resources...");
  transition_to(lifecycle_msgs::msg::Transition::TRANSITION_CLEANUP);

  RCLCPP_INFO(
    this->get_logger(),
    "Watchdog session concluded successfully. Final State: [%s].",
    get_state().c_str());
}

}  // namespace ros2_learning_lifecycle

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto watchdog = std::make_shared<ros2_learning_lifecycle::AutomatedLifecycleWatchdog>();
  watchdog->execute_managed_session(3.0);
  rclcpp::shutdown();
  return 0;
}
