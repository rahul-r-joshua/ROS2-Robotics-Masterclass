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
#include <string>
#include "rclcpp/rclcpp.hpp"

using namespace std::chrono_literals;

namespace ros2_learning_nodes
{

class CompanionNode : public rclcpp::Node
{
public:
  explicit CompanionNode(const std::string & node_name = "companion_node_cpp")
  : Node(node_name), count_(0)
  {
    RCLCPP_INFO(this->get_logger(), "Hello from companion node '%s'!", this->get_name());
    timer_ = this->create_wall_timer(
      2000ms,
      std::bind(&CompanionNode::tick_callback, this));
  }

private:
  void tick_callback()
  {
    count_++;
    RCLCPP_INFO(this->get_logger(), "[%s] Companion tick #%zu", this->get_name(), count_);
  }

  rclcpp::TimerBase::SharedPtr timer_;
  size_t count_;
};

}  // namespace ros2_learning_nodes

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<ros2_learning_nodes::CompanionNode>();
  try {
    rclcpp::spin(node);
  } catch (const std::exception & e) {
    RCLCPP_ERROR(node->get_logger(), "Exception caught: %s", e.what());
  }
  rclcpp::shutdown();
  return 0;
}
