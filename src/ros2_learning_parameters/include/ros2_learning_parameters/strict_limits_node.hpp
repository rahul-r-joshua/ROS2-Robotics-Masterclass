/**
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#pragma once

#include <memory>
#include <string>
#include <vector>
#include "rclcpp/rclcpp.hpp"
#include "rcl_interfaces/msg/set_parameters_result.hpp"

namespace ros2_learning_parameters
{

class StrictLimitsRobotNode : public rclcpp::Node
{
public:
  StrictLimitsRobotNode();

private:
  void tick();
  rcl_interfaces::msg::SetParametersResult validate_params(
    const std::vector<rclcpp::Parameter> & params);

  std::string robot_name_;
  double max_speed_;
  bool enabled_;
  bool e_stop_;
  rclcpp::TimerBase::SharedPtr timer_;
  OnSetParametersCallbackHandle::SharedPtr param_callback_handle_;
};

}  // namespace ros2_learning_parameters
