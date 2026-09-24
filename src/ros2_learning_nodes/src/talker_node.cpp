/**
 * Lesson 02: Simple Publisher (C++ Implementation)
 * Author: Rahul Ramasamy
 */

#include "ros2_learning_nodes/talker_node.hpp"
#include <chrono>
#include <memory>

using namespace std::chrono_literals;

namespace ros2_learning_nodes
{

TalkerNode::TalkerNode(const std::string & node_name)
: Node(node_name), count_(0)
{
  publisher_ = this->create_publisher<std_msgs::msg::String>("/chatter_cpp", 10);
  timer_ = this->create_wall_timer(
    1000ms,
    std::bind(&TalkerNode::timer_callback, this));
  RCLCPP_INFO(this->get_logger(), "TalkerNode initialized. Publishing to /chatter_cpp at 1 Hz.");
}

void TalkerNode::timer_callback()
{
  auto message = std_msgs::msg::String();
  message.data = "Hello from ROS 2 C++ Publisher! Count: " + std::to_string(count_++);
  RCLCPP_INFO(this->get_logger(), "Publishing: '%s'", message.data.c_str());
  publisher_->publish(message);
}

}  // namespace ros2_learning_nodes
