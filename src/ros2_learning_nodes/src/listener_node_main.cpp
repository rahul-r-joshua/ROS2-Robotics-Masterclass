/**
 * Main entry point for listener_node_cpp
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#include <memory>
#include "rclcpp/rclcpp.hpp"
#include "ros2_learning_nodes/listener_node.hpp"

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<ros2_learning_nodes::ListenerNode>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
