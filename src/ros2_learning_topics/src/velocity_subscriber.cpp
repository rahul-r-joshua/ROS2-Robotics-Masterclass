/**
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#include "ros2_learning_topics/velocity_subscriber.hpp"

namespace ros2_learning_topics
{

VelocitySubscriber::VelocitySubscriber()
: Node("velocity_subscriber_cpp"), received_samples_(0)
{
  subscription_ = this->create_subscription<geometry_msgs::msg::Twist>(
    "/robot/cmd_vel",
    10,
    std::bind(&VelocitySubscriber::topic_callback, this, std::placeholders::_1));
  RCLCPP_INFO(this->get_logger(), "VelocitySubscriber (C++) waiting for commands on '/robot/cmd_vel'...");
}

void VelocitySubscriber::topic_callback(const geometry_msgs::msg::Twist::SharedPtr msg)
{
  received_samples_++;
  RCLCPP_INFO(
    this->get_logger(),
    "[ROBOT SPEED C++] Linear: %.2f m/s | Angular: %.2f rad/s (Sample #%zu)",
    msg->linear.x, msg->angular.z, received_samples_);
}

}  // namespace ros2_learning_topics

int main(int argc, char * argv[])
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<ros2_learning_topics::VelocitySubscriber>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
