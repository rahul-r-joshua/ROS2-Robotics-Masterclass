#pragma once

#include <memory>
#include "rclcpp/rclcpp.hpp"
#include "example_interfaces/srv/add_two_ints.hpp"

namespace ros2_learning_services
{

class CalculatorClient : public rclcpp::Node
{
public:
  CalculatorClient();
  bool call_service(int64_t a, int64_t b, int64_t & result);

private:
  rclcpp::Client<example_interfaces::srv::AddTwoInts>::SharedPtr client_;
};

}  // namespace ros2_learning_services
