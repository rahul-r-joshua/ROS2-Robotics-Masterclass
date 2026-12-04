/**
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#pragma once

#include <chrono>
#include <memory>
#include "rclcpp/rclcpp.hpp"
#include "geometry_msgs/msg/transform_stamped.hpp"
#include "tf2_ros/transform_broadcaster.h"

namespace ros2_learning_tf2
{

class DynamicFrameBroadcaster : public rclcpp::Node
{
public:
  explicit DynamicFrameBroadcaster(const rclcpp::NodeOptions & options = rclcpp::NodeOptions());
  virtual ~DynamicFrameBroadcaster() = default;

private:
  void broadcast_transform();

  size_t step_;
  std::unique_ptr<tf2_ros::TransformBroadcaster> broadcaster_;
  rclcpp::TimerBase::SharedPtr timer_;
};

}  // namespace ros2_learning_tf2
