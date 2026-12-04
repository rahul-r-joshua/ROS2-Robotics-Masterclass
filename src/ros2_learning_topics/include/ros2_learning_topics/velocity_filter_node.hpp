/**
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#pragma once

#include <memory>
#include "rclcpp/rclcpp.hpp"
#include "geometry_msgs/msg/twist.hpp"

namespace ros2_learning_topics
{

class VelocityFilterNode : public rclcpp::Node
{
public:
  VelocityFilterNode(double max_linear = 0.55, double max_angular = 0.25);

private:
  void filter_callback(const geometry_msgs::msg::Twist::SharedPtr raw_cmd);

  double max_linear_speed_;
  double max_angular_speed_;
  rclcpp::Subscription<geometry_msgs::msg::Twist>::SharedPtr sub_;
  rclcpp::Publisher<geometry_msgs::msg::Twist>::SharedPtr pub_;
};

}  // namespace ros2_learning_topics
