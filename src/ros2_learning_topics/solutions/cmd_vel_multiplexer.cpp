/**
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#include "ros2_learning_topics/cmd_vel_multiplexer.hpp"

namespace ros2_learning_topics
{

CmdVelMultiplexer::CmdVelMultiplexer()
: Node("cmd_vel_multiplexer_cpp"), autonomous_enabled_(true)
{
  pub_cmd_vel_ = this->create_publisher<geometry_msgs::msg::Twist>("/robot/cmd_vel", 10);

  sub_nav_ = this->create_subscription<geometry_msgs::msg::Twist>(
    "/robot/nav_cmd_vel",
    10,
    std::bind(&CmdVelMultiplexer::nav_callback, this, std::placeholders::_1));

  sub_teleop_ = this->create_subscription<geometry_msgs::msg::Twist>(
    "/robot/teleop_cmd_vel",
    10,
    std::bind(&CmdVelMultiplexer::teleop_callback, this, std::placeholders::_1));

  sub_select_ = this->create_subscription<std_msgs::msg::Bool>(
    "/robot/enable_autonomous",
    10,
    std::bind(&CmdVelMultiplexer::select_callback, this, std::placeholders::_1));

  RCLCPP_INFO(this->get_logger(), "CmdVelMultiplexer (C++) active. Routing commands to /robot/cmd_vel.");
}

void CmdVelMultiplexer::nav_callback(const geometry_msgs::msg::Twist::SharedPtr msg)
{
  if (autonomous_enabled_) {
    pub_cmd_vel_->publish(*msg);
    RCLCPP_INFO(this->get_logger(), "[MUX ROUTE: AUTO] Passing nav command");
  }
}

void CmdVelMultiplexer::teleop_callback(const geometry_msgs::msg::Twist::SharedPtr msg)
{
  if (!autonomous_enabled_) {
    pub_cmd_vel_->publish(*msg);
    RCLCPP_INFO(this->get_logger(), "[MUX ROUTE: TELEOP] Passing manual command");
  }
}

void CmdVelMultiplexer::select_callback(const std_msgs::msg::Bool::SharedPtr msg)
{
  autonomous_enabled_ = msg->data;
  RCLCPP_INFO(
    this->get_logger(),
    "[MUX SWITCH] Autonomous Mode is now: %s",
    autonomous_enabled_ ? "ENABLED" : "DISABLED (TELEOP PRIORITY)");
}

}  // namespace ros2_learning_topics

int main(int argc, char * argv[])
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<ros2_learning_topics::CmdVelMultiplexer>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
