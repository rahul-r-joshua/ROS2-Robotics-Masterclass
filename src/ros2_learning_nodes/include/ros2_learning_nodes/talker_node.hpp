/**
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#ifndef ROS2_LEARNING_NODES_CPP__TALKER_NODE_HPP_
#define ROS2_LEARNING_NODES_CPP__TALKER_NODE_HPP_

#include <chrono>
#include <memory>
#include <string>
#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/string.hpp"

namespace ros2_learning_nodes
{

/**
 * @brief A beginner-friendly C++ publisher node demonstrating topic publishers
 *        with standard string messages.
 */
class TalkerNode : public rclcpp::Node
{
public:
  explicit TalkerNode(const std::string & node_name = "talker_node_cpp");
  virtual ~TalkerNode() = default;

private:
  void timer_callback();

  rclcpp::Publisher<std_msgs::msg::String>::SharedPtr publisher_;
  rclcpp::TimerBase::SharedPtr timer_;
  size_t count_;
};

}  // namespace ros2_learning_nodes

#endif  // ROS2_LEARNING_NODES_CPP__TALKER_NODE_HPP_
