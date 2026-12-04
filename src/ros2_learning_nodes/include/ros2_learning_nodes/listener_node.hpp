/**
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#ifndef ROS2_LEARNING_NODES_CPP__LISTENER_NODE_HPP_
#define ROS2_LEARNING_NODES_CPP__LISTENER_NODE_HPP_

#include <memory>
#include <string>
#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/string.hpp"

namespace ros2_learning_nodes
{

/**
 * @brief A beginner-friendly C++ subscriber node demonstrating topic subscriptions
 *        with standard string messages.
 */
class ListenerNode : public rclcpp::Node
{
public:
  explicit ListenerNode(const std::string & node_name = "listener_node_cpp");
  virtual ~ListenerNode() = default;

private:
  void topic_callback(const std_msgs::msg::String::SharedPtr msg);

  rclcpp::Subscription<std_msgs::msg::String>::SharedPtr subscription_;
};

}  // namespace ros2_learning_nodes

#endif  // ROS2_LEARNING_NODES_CPP__LISTENER_NODE_HPP_
