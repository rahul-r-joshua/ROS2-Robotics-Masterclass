/**
 * @file sensor_coordinate_listener.cpp
 * @brief Lesson 07: Sensor Coordinate Listener in C++
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#include "ros2_learning_tf2/sensor_coordinate_listener.hpp"
#include "tf2/time.h"

using namespace std::chrono_literals;

namespace ros2_learning_tf2
{

SensorCoordinateListener::SensorCoordinateListener(const rclcpp::NodeOptions & options)
: Node("sensor_coordinate_listener", options)
{
  tf_buffer_ = std::make_unique<tf2_ros::Buffer>(this->get_clock());
  tf_listener_ = std::make_shared<tf2_ros::TransformListener>(*tf_buffer_);

  timer_ = this->create_wall_timer(
    1s, std::bind(&SensorCoordinateListener::lookup_and_transform, this));

  RCLCPP_INFO(this->get_logger(),
    "SensorCoordinateListener ready (C++). Listening for 'world' <-> 'laser_sensor' transforms...");
}

void SensorCoordinateListener::lookup_and_transform()
{
  double obstacle_in_laser_x = 1.50;
  double obstacle_in_laser_y = 0.0;

  try {
    // 1. Lookup transform from 'world' to 'laser_sensor'
    geometry_msgs::msg::TransformStamped tf_world_to_laser =
      tf_buffer_->lookupTransform("world", "laser_sensor", tf2::TimePointZero, tf2::durationFromSec(0.2));

    double laser_world_x = tf_world_to_laser.transform.translation.x;
    double laser_world_y = tf_world_to_laser.transform.translation.y;

    // 2. Lookup transform from 'robot_base' to 'laser_sensor'
    geometry_msgs::msg::TransformStamped tf_base_to_laser =
      tf_buffer_->lookupTransform("robot_base", "laser_sensor", tf2::TimePointZero, tf2::durationFromSec(0.2));

    double laser_base_x = tf_base_to_laser.transform.translation.x;
    double obstacle_base_x = obstacle_in_laser_x + laser_base_x;

    RCLCPP_INFO(this->get_logger(),
      "[COORDINATE RESOLUTION]\n"
      "  * Detected Obstacle in 'laser_sensor' frame : (x=%.2f m, y=%.2f m)\n"
      "  * Obstacle in 'robot_base' frame            : (x=%.2f m)\n"
      "  * Laser Sensor origin in 'world' frame     : (x=%.2f m, y=%.2f m)\n"
      "  -------------------------------------------------------",
      obstacle_in_laser_x, obstacle_in_laser_y, obstacle_base_x, laser_world_x, laser_world_y);

  } catch (const tf2::TransformException & ex) {
    RCLCPP_WARN(this->get_logger(), "Transform lookup waiting: %s", ex.what());
  }
}

}  // namespace ros2_learning_tf2

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<ros2_learning_tf2::SensorCoordinateListener>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
