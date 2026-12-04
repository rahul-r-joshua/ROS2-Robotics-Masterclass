/**
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#include "ros2_learning_topics/simple_publisher.hpp"

using namespace std::chrono_literals;

namespace ros2_learning_topics
{

SimplePublisher::SimplePublisher()
: Node("simple_publisher_cpp"), count_(0)
{
  publisher_ = this->create_publisher<std_msgs::msg::String>("/chatter", 10);
  timer_ = this->create_wall_timer(
    1000ms,
    std::bind(&SimplePublisher::timer_callback, this));
  RCLCPP_INFO(this->get_logger(), "SimplePublisher (C++) broadcasting on '/chatter' at 1 Hz.");
}

void SimplePublisher::timer_callback()
{
  auto message = std_msgs::msg::String();
  message.data = "Hello from C++ Publisher! Count: " + std::to_string(count_++);
  publisher_->publish(message);
  RCLCPP_INFO(this->get_logger(), "Published: '%s'", message.data.c_str());
}

}  // namespace ros2_learning_topics

int main(int argc, char * argv[])
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<ros2_learning_topics::SimplePublisher>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
