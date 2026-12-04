/**
 * Lesson 09: Lifecycle Sensor Node (C++)
 * Implements a managed sensor node using rclcpp_lifecycle::LifecycleNode.
 * Demonstrates transitions between:
 * - unconfigured
 * - inactive
 * - active
 * - finalized
 * The node ONLY transmits sensor data when in the ACTIVE state.
 *
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#include "ros2_learning_lifecycle/lifecycle_sensor_node.hpp"

namespace ros2_learning_lifecycle
{

LifecycleSensorNode::LifecycleSensorNode(const rclcpp::NodeOptions & options)
: rclcpp_lifecycle::LifecycleNode("lifecycle_sensor_node", options), reading_count_(0)
{
  RCLCPP_INFO(this->get_logger(), "LifecycleSensorNode constructed. Current State: [UNCONFIGURED]");
}

CallbackReturn LifecycleSensorNode::on_configure(const rclcpp_lifecycle::State & state)
{
  RCLCPP_INFO(
    this->get_logger(),
    "on_configure() callback called from state: [%s]",
    state.label().c_str());

  // Create lifecycle publisher (inactive by default)
  pub_ = this->create_publisher<std_msgs::msg::String>("lifecycle_sensor/readings", 10);

  // Create wall timer (fires every 1.0s, but only publishes if active)
  timer_ = this->create_wall_timer(
    std::chrono::seconds(1),
    std::bind(&LifecycleSensorNode::timer_callback, this));

  RCLCPP_INFO(this->get_logger(), "Configuration complete. Transitioning to [INACTIVE].");
  return CallbackReturn::SUCCESS;
}

CallbackReturn LifecycleSensorNode::on_activate(const rclcpp_lifecycle::State & state)
{
  RCLCPP_INFO(
    this->get_logger(),
    "on_activate() callback called from state: [%s]",
    state.label().c_str());

  if (pub_) {
    pub_->on_activate();
  }

  RCLCPP_INFO(this->get_logger(), "Starting sensor data acquisition! State is now [ACTIVE].");
  return CallbackReturn::SUCCESS;
}

CallbackReturn LifecycleSensorNode::on_deactivate(const rclcpp_lifecycle::State & state)
{
  RCLCPP_INFO(
    this->get_logger(),
    "on_deactivate() callback called from state: [%s]",
    state.label().c_str());

  if (pub_) {
    pub_->on_deactivate();
  }

  RCLCPP_INFO(this->get_logger(), "Stopping sensor data transmission. State is now [INACTIVE].");
  return CallbackReturn::SUCCESS;
}

CallbackReturn LifecycleSensorNode::on_cleanup(const rclcpp_lifecycle::State & state)
{
  RCLCPP_INFO(
    this->get_logger(),
    "on_cleanup() callback called from state: [%s]",
    state.label().c_str());

  timer_.reset();
  pub_.reset();

  RCLCPP_INFO(this->get_logger(), "Cleanup complete. Node reset to [UNCONFIGURED].");
  return CallbackReturn::SUCCESS;
}

CallbackReturn LifecycleSensorNode::on_shutdown(const rclcpp_lifecycle::State & state)
{
  RCLCPP_INFO(
    this->get_logger(),
    "on_shutdown() callback called from state: [%s]. Finalizing.",
    state.label().c_str());

  timer_.reset();
  pub_.reset();

  return CallbackReturn::SUCCESS;
}

void LifecycleSensorNode::timer_callback()
{
  if (pub_ && pub_->is_activated()) {
    reading_count_++;
    auto msg = std::make_unique<std_msgs::msg::String>();
    msg->data = "Sensor Laser Scan Data #" + std::to_string(reading_count_) + " - Range: 2.85m";
    RCLCPP_INFO(this->get_logger(), "[ACTIVE PUBLISH] %s", msg->data.c_str());
    pub_->publish(std::move(msg));
  } else {
    RCLCPP_DEBUG(this->get_logger(), "Timer ticked, but publisher is INACTIVE. Suppressing output.");
  }
}

}  // namespace ros2_learning_lifecycle

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<ros2_learning_lifecycle::LifecycleSensorNode>();
  rclcpp::spin(node->get_node_base_interface());
  rclcpp::shutdown();
  return 0;
}
