/**
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

// Copyright 2026 Rahul Ramasamy
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include <chrono>
#include <memory>
#include "rclcpp/rclcpp.hpp"

using namespace std::chrono_literals;

class SensorMonitorNodeCpp : public rclcpp::Node
{
public:
  SensorMonitorNodeCpp()
  : Node("sensor_monitor_node_cpp"),
    reading_count_(0)
  {
    RCLCPP_INFO(this->get_logger(), "Initialized sensor_monitor_node_cpp at 2.0 Hz");
    timer_ = this->create_wall_timer(
      500ms,
      std::bind(&SensorMonitorNodeCpp::monitor_callback, this));
  }

private:
  void monitor_callback()
  {
    reading_count_++;
    RCLCPP_INFO(
      this->get_logger(),
      "[sensor_monitor_node_cpp] Sensor check cycle #%zu - Status: HEALTHY",
      reading_count_);
  }

  rclcpp::TimerBase::SharedPtr timer_;
  size_t reading_count_;
};

int main(int argc, char * argv[])
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<SensorMonitorNodeCpp>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
