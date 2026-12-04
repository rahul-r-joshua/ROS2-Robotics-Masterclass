/**
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#include "ros2_learning_launch/system_monitor.hpp"

namespace ros2_learning_launch
{

SystemMonitor::SystemMonitor()
: Node("system_monitor")
{
  sub_ = this->create_subscription<std_msgs::msg::Float32>(
    "sensor/filtered_data", 10,
    std::bind(&SystemMonitor::monitor_callback, this, std::placeholders::_1));

  RCLCPP_INFO(this->get_logger(),
    "SystemMonitor listening to 'sensor/filtered_data' for safety diagnostics (C++)...");
}

void SystemMonitor::monitor_callback(const std_msgs::msg::Float32::SharedPtr msg)
{
  if (msg->data < 1.5f) {
    RCLCPP_WARN(this->get_logger(), "PROXIMITY ALERT! Object close at %.2f m!", msg->data);
  } else {
    RCLCPP_INFO(this->get_logger(), "[MONITOR] Clearance safe: %.2f m", msg->data);
  }
}

}  // namespace ros2_learning_launch

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<ros2_learning_launch::SystemMonitor>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
