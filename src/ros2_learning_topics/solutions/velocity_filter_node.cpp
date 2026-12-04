/**
 * @file velocity_filter_node.cpp
 * @brief Solution to Lesson 02 Challenge: Velocity Safety Filter in C++
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#include "ros2_learning_topics/velocity_filter_node.hpp"
#include <cmath>

namespace ros2_learning_topics
{

VelocityFilterNode::VelocityFilterNode(double max_linear, double max_angular)
: Node("velocity_filter_node_cpp"),
  max_linear_speed_(max_linear),
  max_angular_speed_(max_angular)
{
  sub_ = this->create_subscription<geometry_msgs::msg::Twist>(
    "/robot/cmd_vel",
    10,
    std::bind(&VelocityFilterNode::filter_callback, this, std::placeholders::_1));

  pub_ = this->create_publisher<geometry_msgs::msg::Twist>("/robot/safe_cmd_vel", 10);

  RCLCPP_INFO(this->get_logger(),
    "VelocityFilterNode (C++) active: Clamping linear <= %.2f m/s, angular <= %.2f rad/s",
    max_linear_speed_, max_angular_speed_);
}

void VelocityFilterNode::filter_callback(const geometry_msgs::msg::Twist::SharedPtr raw_cmd)
{
  geometry_msgs::msg::Twist safe_cmd;

  // Check and clamp linear speed
  if (raw_cmd->linear.x > max_linear_speed_) {
    RCLCPP_WARN(this->get_logger(),
      "Clamping linear speed from %.2f to %.2f m/s!",
      raw_cmd->linear.x, max_linear_speed_);
    safe_cmd.linear.x = max_linear_speed_;
  } else if (raw_cmd->linear.x < -max_linear_speed_) {
    safe_cmd.linear.x = -max_linear_speed_;
  } else {
    safe_cmd.linear.x = raw_cmd->linear.x;
  }

  // Check and clamp angular speed
  if (std::abs(raw_cmd->angular.z) > max_angular_speed_) {
    double sign = (raw_cmd->angular.z > 0.0) ? 1.0 : -1.0;
    safe_cmd.angular.z = sign * max_angular_speed_;
  } else {
    safe_cmd.angular.z = raw_cmd->angular.z;
  }

  pub_->publish(safe_cmd);
}

}  // namespace ros2_learning_topics

int main(int argc, char * argv[])
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<ros2_learning_topics::VelocityFilterNode>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
