/**
 * @file static_frame_broadcaster.cpp
 * @brief Lesson 07: Static Frame Broadcaster in C++
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#include "ros2_learning_tf2/static_frame_broadcaster.hpp"

namespace ros2_learning_tf2
{

StaticFrameBroadcaster::StaticFrameBroadcaster(const rclcpp::NodeOptions & options)
: Node("static_frame_broadcaster", options)
{
  broadcaster_ = std::make_shared<tf2_ros::StaticTransformBroadcaster>(this);

  geometry_msgs::msg::TransformStamped t;
  t.header.stamp = this->get_clock()->now();
  t.header.frame_id = "robot_base";
  t.child_frame_id = "laser_sensor";

  t.transform.translation.x = 0.20;
  t.transform.translation.y = 0.0;
  t.transform.translation.z = 0.15;

  t.transform.rotation.x = 0.0;
  t.transform.rotation.y = 0.0;
  t.transform.rotation.z = 0.0;
  t.transform.rotation.w = 1.0;

  broadcaster_->sendTransform(t);

  RCLCPP_INFO(this->get_logger(),
    "Published STATIC transform (C++): '%s' -> '%s' [x=%.2f, y=%.2f, z=%.2f]",
    t.header.frame_id.c_str(), t.child_frame_id.c_str(),
    t.transform.translation.x, t.transform.translation.y, t.transform.translation.z);
}

}  // namespace ros2_learning_tf2

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<ros2_learning_tf2::StaticFrameBroadcaster>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
