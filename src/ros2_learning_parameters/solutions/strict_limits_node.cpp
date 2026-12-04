/**
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#include "ros2_learning_parameters/strict_limits_node.hpp"

using namespace std::chrono_literals;

namespace ros2_learning_parameters
{

StrictLimitsRobotNode::StrictLimitsRobotNode()
: Node("strict_limits_robot_node")
{
  this->declare_parameter<std::string>("robot_name", "sentinel_rover");
  this->declare_parameter<double>("max_speed", 1.0);
  this->declare_parameter<bool>("enabled", true);
  this->declare_parameter<bool>("emergency_stop_triggered", false);

  robot_name_ = this->get_parameter("robot_name").as_string();
  max_speed_ = this->get_parameter("max_speed").as_double();
  enabled_ = this->get_parameter("enabled").as_bool();
  e_stop_ = this->get_parameter("emergency_stop_triggered").as_bool();

  param_callback_handle_ = this->add_on_set_parameters_callback(
    std::bind(&StrictLimitsRobotNode::validate_params, this, std::placeholders::_1));

  timer_ = this->create_wall_timer(1s, std::bind(&StrictLimitsRobotNode::tick, this));

  RCLCPP_INFO(this->get_logger(), "StrictLimitsRobotNode running (C++): %s, E-Stop: %s",
    robot_name_.c_str(), e_stop_ ? "true" : "false");
}

void StrictLimitsRobotNode::tick()
{
  if (e_stop_) {
    RCLCPP_ERROR(this->get_logger(), "[%s] HARD EMERGENCY STOP ACTIVE! Movement locked.", robot_name_.c_str());
  } else if (!enabled_) {
    RCLCPP_WARN(this->get_logger(), "[%s] System disabled.", robot_name_.c_str());
  } else {
    RCLCPP_INFO(this->get_logger(), "[%s] System nominal. Speed limit: %.1f m/s", robot_name_.c_str(), max_speed_);
  }
}

rcl_interfaces::msg::SetParametersResult StrictLimitsRobotNode::validate_params(
  const std::vector<rclcpp::Parameter> & params)
{
  rcl_interfaces::msg::SetParametersResult result;
  result.successful = true;

  bool next_e_stop = e_stop_;
  double next_max_speed = max_speed_;
  bool next_enabled = enabled_;
  std::string next_robot_name = robot_name_;
  bool speed_set = false;
  bool enabled_set = false;

  for (const auto & p : params) {
    if (p.get_name() == "emergency_stop_triggered") {
      next_e_stop = p.as_bool();
    } else if (p.get_name() == "enabled") {
      next_enabled = p.as_bool();
      enabled_set = true;
    } else if (p.get_name() == "robot_name") {
      next_robot_name = p.as_string();
    } else if (p.get_name() == "max_speed") {
      double val = p.as_double();
      if (val < 0.0 || val > 2.0) {
        result.successful = false;
        result.reason = "Strict limit exceeded: speed must be between 0.0 and 2.0 m/s.";
        return result;
      }
      next_max_speed = val;
      speed_set = true;
    }
  }

  if (next_e_stop && speed_set && next_max_speed > 0.0) {
    result.successful = false;
    result.reason = "Cannot increase speed while Emergency Stop is active!";
    return result;
  }
  if (next_e_stop && enabled_set && next_enabled) {
    result.successful = false;
    result.reason = "Cannot enable robot while Emergency Stop is active!";
    return result;
  }

  e_stop_ = next_e_stop;
  robot_name_ = next_robot_name;
  if (e_stop_) {
    enabled_ = false;
    max_speed_ = 0.0;
    RCLCPP_ERROR(this->get_logger(), "EMERGENCY STOP TRIGGERED! Disabling robot immediately.");
  } else {
    enabled_ = next_enabled;
    max_speed_ = next_max_speed;
  }
  return result;
}

}  // namespace ros2_learning_parameters

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<ros2_learning_parameters::StrictLimitsRobotNode>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
