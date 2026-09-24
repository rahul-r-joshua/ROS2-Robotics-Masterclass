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

  for (const auto & p : params) {
    if (p.get_name() == "emergency_stop_triggered") {
      e_stop_ = p.as_bool();
      if (e_stop_) {
        enabled_ = false;
        max_speed_ = 0.0;
        RCLCPP_ERROR(this->get_logger(), "EMERGENCY STOP TRIGGERED! Disabling robot immediately.");
      }
    } else if (p.get_name() == "max_speed") {
      if (e_stop_ && p.as_double() > 0.0) {
        result.successful = false;
        result.reason = "Cannot increase speed while Emergency Stop is active!";
        return result;
      }
      if (p.as_double() < 0.0 || p.as_double() > 2.0) {
        result.successful = false;
        result.reason = "Strict limit exceeded: speed must be between 0.0 and 2.0 m/s.";
        return result;
      }
      max_speed_ = p.as_double();
    }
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
