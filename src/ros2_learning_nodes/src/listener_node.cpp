/**
 * Lesson 02: Simple Subscriber (C++ Implementation)
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#include "ros2_learning_nodes/listener_node.hpp"
#include <memory>

namespace ros2_learning_nodes
{

ListenerNode::ListenerNode(const std::string & node_name)
: Node(node_name)
{
  subscription_ = this->create_subscription<std_msgs::msg::String>(
    "/chatter_cpp", 10,
    std::bind(&ListenerNode::topic_callback, this, std::placeholders::_1));
  RCLCPP_INFO(this->get_logger(), "ListenerNode initialized. Subscribed to /chatter_cpp.");
}

void ListenerNode::topic_callback(const std_msgs::msg::String::SharedPtr msg)
{
  RCLCPP_INFO(this->get_logger(), "Received message: '%s'", msg->data.c_str());
}

}  // namespace ros2_learning_nodes
