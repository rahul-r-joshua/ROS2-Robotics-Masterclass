#pragma once

#include <memory>
#include "rclcpp/rclcpp.hpp"
#include "geometry_msgs/msg/twist.hpp"

namespace ros2_learning_topics
{

class VelocitySubscriber : public rclcpp::Node
{
public:
  VelocitySubscriber();

private:
  void topic_callback(const geometry_msgs::msg::Twist::SharedPtr msg);

  rclcpp::Subscription<geometry_msgs::msg::Twist>::SharedPtr subscription_;
  size_t received_samples_;
};

}  // namespace ros2_learning_topics
