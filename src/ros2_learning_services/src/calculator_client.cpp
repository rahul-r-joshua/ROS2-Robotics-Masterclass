/**
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#include <chrono>
#include <cstdlib>
#include "ros2_learning_services/calculator_client.hpp"

using namespace std::chrono_literals;

namespace ros2_learning_services
{

CalculatorClient::CalculatorClient()
: Node("calculator_client_cpp")
{
  client_ = this->create_client<example_interfaces::srv::AddTwoInts>("add_two_ints");
}

bool CalculatorClient::call_service(int64_t a, int64_t b, int64_t & result)
{
  RCLCPP_INFO(this->get_logger(), "Calculator Client (C++) waiting for 'add_two_ints' service...");
  while (!client_->wait_for_service(1s)) {
    if (!rclcpp::ok()) {
      RCLCPP_ERROR(this->get_logger(), "Interrupted while waiting for service. Exiting.");
      return false;
    }
    RCLCPP_INFO(this->get_logger(), "Service not available, waiting again...");
  }

  auto request = std::make_shared<example_interfaces::srv::AddTwoInts::Request>();
  request->a = a;
  request->b = b;

  RCLCPP_INFO(this->get_logger(), "Sending request (C++): a=%ld, b=%ld", a, b);

  auto result_future = client_->async_send_request(request);
  if (rclcpp::spin_until_future_complete(this->get_node_base_interface(), result_future) ==
    rclcpp::FutureReturnCode::SUCCESS)
  {
    auto response = result_future.get();
    result = response->sum;
    RCLCPP_INFO(this->get_logger(), "Received response (C++): Sum = %ld", result);
    return true;
  }
  RCLCPP_ERROR(this->get_logger(), "Failed to call service add_two_ints");
  return false;
}

}  // namespace ros2_learning_services

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);

  int64_t a = 20;
  int64_t b = 22;
  auto non_ros_args = rclcpp::remove_ros_arguments(argc, argv);
  if (non_ros_args.size() >= 2) {
    a = std::atoll(non_ros_args[1].c_str());
  }
  if (non_ros_args.size() >= 3) {
    b = std::atoll(non_ros_args[2].c_str());
  }

  auto client_node = std::make_shared<ros2_learning_services::CalculatorClient>();
  int64_t sum = 0;
  bool ok = client_node->call_service(a, b, sum);

  rclcpp::shutdown();
  return ok ? 0 : 1;
}
