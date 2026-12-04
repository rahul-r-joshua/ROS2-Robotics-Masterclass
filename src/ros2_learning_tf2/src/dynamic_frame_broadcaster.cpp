/**
 * @file dynamic_frame_broadcaster.cpp
 * @brief Lesson 07: Dynamic Frame Broadcaster in C++
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#include "ros2_learning_tf2/dynamic_frame_broadcaster.hpp"

using namespace std::chrono_literals;

namespace ros2_learning_tf2
{

DynamicFrameBroadcaster::DynamicFrameBroadcaster(const rclcpp::NodeOptions & options)
: Node("dynamic_frame_broadcaster", options), step_(0)
{
  broadcaster_ = std::make_unique<tf2_ros::TransformBroadcaster>(*this);

  timer_ = this->create_wall_timer(
    100ms, std::bind(&DynamicFrameBroadcaster::broadcast_transform, this));

  RCLCPP_INFO(this->get_logger(),
    "Dynamic TF broadcaster active (C++): broadcasting 'world' -> 'robot_base' @ 10 Hz");
}

void DynamicFrameBroadcaster::broadcast_transform()
{
  step_++;
  double t = step_ * 0.1;

  double x_pos = 0.2 * t;
  double yaw = 0.1 * std::sin(t);

  geometry_msgs::msg::TransformStamped transform;
  transform.header.stamp = this->get_clock()->now();
  transform.header.frame_id = "world";
  transform.child_frame_id = "robot_base";

  transform.transform.translation.x = std::round(x_pos * 1000.0) / 1000.0;
  transform.transform.translation.y = std::round(0.5 * std::sin(t * 0.5) * 1000.0) / 1000.0;
  transform.transform.translation.z = 0.0;

  transform.transform.rotation.x = 0.0;
  transform.transform.rotation.y = 0.0;
  transform.transform.rotation.z = std::sin(yaw / 2.0);
  transform.transform.rotation.w = std::cos(yaw / 2.0);

  broadcaster_->sendTransform(transform);
}

}  // namespace ros2_learning_tf2

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<ros2_learning_tf2::DynamicFrameBroadcaster>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
