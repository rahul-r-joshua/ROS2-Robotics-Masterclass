/**
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#pragma once

#include <memory>
#include "rclcpp/rclcpp.hpp"
#include "example_interfaces/srv/add_two_ints.hpp"

namespace ros2_learning_services
{

class CalculatorServer : public rclcpp::Node
{
public:
  CalculatorServer();

private:
  void add_callback(
    const std::shared_ptr<example_interfaces::srv::AddTwoInts::Request> request,
    std::shared_ptr<example_interfaces::srv::AddTwoInts::Response> response);

  rclcpp::Service<example_interfaces::srv::AddTwoInts>::SharedPtr service_;
};

}  // namespace ros2_learning_services
