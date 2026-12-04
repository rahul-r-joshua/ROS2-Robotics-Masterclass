/**
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#ifndef ROS2_LEARNING_NODES_CPP__HELLO_NODE_HPP_
#define ROS2_LEARNING_NODES_CPP__HELLO_NODE_HPP_

#include <chrono>
#include <memory>
#include <string>
#include "rclcpp/rclcpp.hpp"

namespace ros2_learning_nodes
{

/**
 * @brief A beginner-friendly C++ ROS 2 node demonstrating class inheritance from
 *        rclcpp::Node, periodic timer callbacks (heartbeat), and logging.
 */
class HelloNode : public rclcpp::Node
{
public:
  explicit HelloNode(
    const std::string & node_name = "hello_node_cpp",
    const std::chrono::milliseconds & timer_period = std::chrono::milliseconds(1000));

  virtual ~HelloNode() = default;

private:
  void timer_callback();

  rclcpp::TimerBase::SharedPtr timer_;
  size_t counter_;
  std::chrono::milliseconds timer_period_;
};

}  // namespace ros2_learning_nodes

#endif  // ROS2_LEARNING_NODES_CPP__HELLO_NODE_HPP_
