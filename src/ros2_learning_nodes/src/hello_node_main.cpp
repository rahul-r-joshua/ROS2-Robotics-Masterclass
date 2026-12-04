/**
 * Main entry point for hello_node_cpp
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#include <memory>
#include "rclcpp/rclcpp.hpp"
#include "ros2_learning_nodes/hello_node.hpp"

int main(int argc, char ** argv)
{
  // Initialize the ROS 2 C++ client library
  rclcpp::init(argc, argv);

  auto node = std::make_shared<ros2_learning_nodes::HelloNode>();

  RCLCPP_INFO(node->get_logger(), "Spinning C++ hello_node... Press Ctrl+C to stop.");

  try {
    // Keep node running and dispatching timer callbacks
    rclcpp::spin(node);
  } catch (const std::exception & e) {
    RCLCPP_ERROR(node->get_logger(), "Exception caught in spin: %s", e.what());
  }

  // Clean shutdown handling
  RCLCPP_INFO(node->get_logger(), "Shutting down C++ node cleanly.");
  rclcpp::shutdown();
  return 0;
}
