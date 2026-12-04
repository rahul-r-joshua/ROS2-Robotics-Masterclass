/**
 * Lesson 01: Hello Node (C++ Implementation)
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 *
 * Demonstrates fundamental rclcpp node creation, periodic timers (heartbeats),
 * and clean context shutdown.
 */

#include "ros2_learning_nodes/hello_node.hpp"
#include <chrono>
#include <memory>

using namespace std::chrono_literals;

namespace ros2_learning_nodes
{

HelloNode::HelloNode(
  const std::string & node_name,
  const std::chrono::milliseconds & timer_period)
: Node(node_name), counter_(0), timer_period_(timer_period)
{
  // Display personalized beginner-friendly greeting
  RCLCPP_INFO(this->get_logger(), "Hello Rahul! Welcome to ROS 2 Robotics Learning Lab (C++).");
  RCLCPP_INFO(
    this->get_logger(),
    "Heartbeat interval set to %ld ms.",
    timer_period_.count());

  // Periodic heartbeat timer
  timer_ = this->create_wall_timer(
    timer_period_,
    std::bind(&HelloNode::timer_callback, this));
}

void HelloNode::timer_callback()
{
  counter_++;
  RCLCPP_INFO(
    this->get_logger(),
    "Heartbeat #%zu - ROS 2 is running smoothly.",
    counter_);
}

}  // namespace ros2_learning_nodes
