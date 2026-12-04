/**
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#pragma once

#include <memory>
#include "rclcpp/rclcpp.hpp"
#include "geometry_msgs/msg/transform_stamped.hpp"
#include "tf2_ros/static_transform_broadcaster.h"

namespace ros2_learning_tf2
{

class StaticFrameBroadcaster : public rclcpp::Node
{
public:
  explicit StaticFrameBroadcaster(const rclcpp::NodeOptions & options = rclcpp::NodeOptions());
  virtual ~StaticFrameBroadcaster() = default;

private:
  std::shared_ptr<tf2_ros::StaticTransformBroadcaster> broadcaster_;
};

}  // namespace ros2_learning_tf2
