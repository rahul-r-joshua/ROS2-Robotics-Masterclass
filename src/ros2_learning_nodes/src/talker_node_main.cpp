/**
 * Main entry point for talker_node_cpp
 * Author: Rahul Ramasamy
 */

#include <memory>
#include "rclcpp/rclcpp.hpp"
#include "ros2_learning_nodes/talker_node.hpp"

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<ros2_learning_nodes::TalkerNode>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
