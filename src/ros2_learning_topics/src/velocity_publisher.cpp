/**
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#include "ros2_learning_topics/velocity_publisher.hpp"
#include <cmath>

using namespace std::chrono_literals;

namespace ros2_learning_topics
{

VelocityPublisher::VelocityPublisher()
: Node("velocity_publisher_cpp"), step_(0)
{
  publisher_ = this->create_publisher<geometry_msgs::msg::Twist>("/robot/cmd_vel", 10);
  timer_ = this->create_wall_timer(
    200ms,  // 5 Hz
    std::bind(&VelocityPublisher::timer_callback, this));
  RCLCPP_INFO(this->get_logger(), "VelocityPublisher (C++) active on '/robot/cmd_vel' at 5.0 Hz.");
}

void VelocityPublisher::timer_callback()
{
  step_++;
  auto msg = geometry_msgs::msg::Twist();
  msg.linear.x = 0.5 + 0.2 * std::sin(step_ * 0.1);
  msg.linear.y = 0.0;
  msg.linear.z = 0.0;
  msg.angular.x = 0.0;
  msg.angular.y = 0.0;
  msg.angular.z = 0.3 * std::cos(step_ * 0.1);

  publisher_->publish(msg);
  RCLCPP_INFO(
    this->get_logger(),
    "Sent /robot/cmd_vel (C++) -> Linear X: %.2f m/s, Angular Z: %.2f rad/s",
    msg.linear.x, msg.angular.z);
}

}  // namespace ros2_learning_topics

int main(int argc, char * argv[])
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<ros2_learning_topics::VelocityPublisher>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
