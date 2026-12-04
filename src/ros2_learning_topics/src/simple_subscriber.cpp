/**
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#include "ros2_learning_topics/simple_subscriber.hpp"

namespace ros2_learning_topics
{

SimpleSubscriber::SimpleSubscriber()
: Node("simple_subscriber_cpp")
{
  subscription_ = this->create_subscription<std_msgs::msg::String>(
    "/chatter",
    10,
    std::bind(&SimpleSubscriber::topic_callback, this, std::placeholders::_1));
  RCLCPP_INFO(this->get_logger(), "SimpleSubscriber (C++) listening on '/chatter'...");
}

void SimpleSubscriber::topic_callback(const std_msgs::msg::String::SharedPtr msg)
{
  RCLCPP_INFO(this->get_logger(), "Received: '%s'", msg->data.c_str());
}

}  // namespace ros2_learning_topics

int main(int argc, char * argv[])
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<ros2_learning_topics::SimpleSubscriber>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
