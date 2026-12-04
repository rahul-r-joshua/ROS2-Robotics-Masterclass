/**
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#include "ros2_learning_services/calculator_server.hpp"

namespace ros2_learning_services
{

CalculatorServer::CalculatorServer()
: Node("calculator_server_cpp")
{
  service_ = this->create_service<example_interfaces::srv::AddTwoInts>(
    "add_two_ints",
    std::bind(&CalculatorServer::add_callback, this, std::placeholders::_1, std::placeholders::_2));
  RCLCPP_INFO(this->get_logger(), "Calculator Service Server (C++) ready on 'add_two_ints'.");
}

void CalculatorServer::add_callback(
  const std::shared_ptr<example_interfaces::srv::AddTwoInts::Request> request,
  std::shared_ptr<example_interfaces::srv::AddTwoInts::Response> response)
{
  response->sum = request->a + request->b;
  RCLCPP_INFO(
    this->get_logger(),
    "Received Request (C++): a=%ld, b=%ld -> Returning sum=%ld",
    request->a, request->b, response->sum);
}

}  // namespace ros2_learning_services

int main(int argc, char * argv[])
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<ros2_learning_services::CalculatorServer>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
