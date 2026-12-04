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
#include "tf2/exceptions.h"
#include "tf2_ros/transform_listener.h"
#include "tf2_ros/buffer.h"

namespace ros2_learning_tf2
{

class SensorCoordinateListener : public rclcpp::Node
{
public:
  explicit SensorCoordinateListener(const rclcpp::NodeOptions & options = rclcpp::NodeOptions());
  virtual ~SensorCoordinateListener() = default;

private:
  void lookup_and_transform();

  std::unique_ptr<tf2_ros::Buffer> tf_buffer_;
  std::shared_ptr<tf2_ros::TransformListener> tf_listener_{nullptr};
  rclcpp::TimerBase::SharedPtr timer_;
};

}  // namespace ros2_learning_tf2
