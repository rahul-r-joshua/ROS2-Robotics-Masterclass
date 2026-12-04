/**
 * @file camera_frame_broadcaster.cpp
 * @brief Solution to Lesson 07 Challenge in C++: Camera Frame Broadcaster
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#include <cmath>
#include "ros2_learning_tf2/camera_frame_broadcaster.hpp"

namespace ros2_learning_tf2
{

CameraFrameBroadcaster::CameraFrameBroadcaster(const rclcpp::NodeOptions & options)
: Node("camera_frame_broadcaster", options)
{
  broadcaster_ = std::make_shared<tf2_ros::StaticTransformBroadcaster>(this);

  double pitch = 0.2;  // ~11.5 deg pitch downward

  geometry_msgs::msg::TransformStamped t;
  t.header.stamp = this->get_clock()->now();
  t.header.frame_id = "robot_base";
  t.child_frame_id = "camera_link";

  t.transform.translation.x = 0.10;
  t.transform.translation.y = 0.0;
  t.transform.translation.z = 0.45;

  t.transform.rotation.x = 0.0;
  t.transform.rotation.y = std::sin(pitch / 2.0);
  t.transform.rotation.z = 0.0;
  t.transform.rotation.w = std::cos(pitch / 2.0);

  broadcaster_->sendTransform(t);

  RCLCPP_INFO(this->get_logger(),
    "Published STATIC camera transform (C++): '%s' -> '%s' (z=%.2f m, pitch=%.2f rad)",
    t.header.frame_id.c_str(), t.child_frame_id.c_str(), t.transform.translation.z, pitch);
}

}  // namespace ros2_learning_tf2

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<ros2_learning_tf2::CameraFrameBroadcaster>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
