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
#include "std_msgs/msg/bool.hpp"

namespace ros2_learning_topics
{

class CmdVelMultiplexer : public rclcpp::Node
{
public:
  CmdVelMultiplexer();

private:
  void nav_callback(const geometry_msgs::msg::Twist::SharedPtr msg);
  void teleop_callback(const geometry_msgs::msg::Twist::SharedPtr msg);
  void select_callback(const std_msgs::msg::Bool::SharedPtr msg);

  rclcpp::Publisher<geometry_msgs::msg::Twist>::SharedPtr pub_cmd_vel_;
  rclcpp::Subscription<geometry_msgs::msg::Twist>::SharedPtr sub_nav_;
  rclcpp::Subscription<geometry_msgs::msg::Twist>::SharedPtr sub_teleop_;
  rclcpp::Subscription<std_msgs::msg::Bool>::SharedPtr sub_select_;
  bool autonomous_enabled_;
};

}  // namespace ros2_learning_topics
