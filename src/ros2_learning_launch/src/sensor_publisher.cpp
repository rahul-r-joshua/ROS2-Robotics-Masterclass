/**
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#include <cmath>
#include "ros2_learning_launch/sensor_publisher.hpp"

namespace ros2_learning_launch
{

SensorPublisher::SensorPublisher()
: Node("sensor_publisher"), gen_(rd_()), dist_(1.0f, 5.0f)
{
  this->declare_parameter<double>("publish_rate", 2.0);
  this->declare_parameter<std::string>("sensor_name", "sonar_range");

  double rate = this->get_parameter("publish_rate").as_double();
  if (rate <= 0.0) {
    RCLCPP_WARN(this->get_logger(), "Invalid publish_rate (%.2f); falling back to 2.0 Hz.", rate);
    rate = 2.0;
  }
  sensor_name_ = this->get_parameter("sensor_name").as_string();

  pub_ = this->create_publisher<std_msgs::msg::Float32>("sensor/raw_data", 10);

  auto period = std::chrono::duration<double>(1.0 / rate);
  timer_ = this->create_wall_timer(
    std::chrono::duration_cast<std::chrono::nanoseconds>(period),
    std::bind(&SensorPublisher::timer_callback, this));

  RCLCPP_INFO(this->get_logger(),
    "SensorPublisher '%s' (C++) publishing on 'sensor/raw_data' at %.1f Hz",
    sensor_name_.c_str(), rate);
}

void SensorPublisher::timer_callback()
{
  auto msg = std_msgs::msg::Float32();
  msg.data = std::round(dist_(gen_) * 100.0f) / 100.0f;
  pub_->publish(msg);
  RCLCPP_INFO(this->get_logger(), "[%s] Raw reading: %.2f m", sensor_name_.c_str(), msg.data);
}

}  // namespace ros2_learning_launch

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<ros2_learning_launch::SensorPublisher>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
