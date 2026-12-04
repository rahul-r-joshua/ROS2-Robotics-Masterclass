/**
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#include <cmath>
#include <numeric>
#include "ros2_learning_launch/data_processor.hpp"

namespace ros2_learning_launch
{

DataProcessor::DataProcessor()
: Node("data_processor")
{
  sub_ = this->create_subscription<std_msgs::msg::Float32>(
    "sensor/raw_data", 10,
    std::bind(&DataProcessor::process_callback, this, std::placeholders::_1));

  pub_ = this->create_publisher<std_msgs::msg::Float32>("sensor/filtered_data", 10);

  RCLCPP_INFO(this->get_logger(),
    "DataProcessor active (C++). Filtering 'sensor/raw_data' -> 'sensor/filtered_data'");
}

void DataProcessor::process_callback(const std_msgs::msg::Float32::SharedPtr msg)
{
  history_.push_back(msg->data);
  if (history_.size() > 5) {
    history_.pop_front();
  }

  float sum = std::accumulate(history_.begin(), history_.end(), 0.0f);
  float avg = sum / history_.size();

  auto out_msg = std_msgs::msg::Float32();
  out_msg.data = std::round(avg * 100.0f) / 100.0f;
  pub_->publish(out_msg);

  RCLCPP_INFO(this->get_logger(),
    "Processed: Raw=%.2f m | 5-pt Moving Average=%.2f m", msg->data, out_msg.data);
}

}  // namespace ros2_learning_launch

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<ros2_learning_launch::DataProcessor>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
