/**
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#include "ros2_learning_parameters/configurable_robot_node.hpp"
#include "rcl_interfaces/msg/parameter_descriptor.hpp"

using namespace std::chrono_literals;

namespace ros2_learning_parameters
{

ConfigurableRobotNode::ConfigurableRobotNode()
: Node("configurable_robot_node")
{
  // 1. Parameter Descriptors
  rcl_interfaces::msg::ParameterDescriptor name_desc;
  name_desc.description = "Human-readable identifier for the robot unit.";

  rcl_interfaces::msg::ParameterDescriptor speed_desc;
  speed_desc.description = "Maximum linear velocity limit in meters/second (0.1 to 3.0).";

  rcl_interfaces::msg::ParameterDescriptor rate_desc;
  rate_desc.description = "Control update frequency in Hertz (0.5 to 20.0).";

  rcl_interfaces::msg::ParameterDescriptor enabled_desc;
  enabled_desc.description = "Master enable switch for robot operations.";

  // 2. Declare parameters with default values
  this->declare_parameter<std::string>("robot_name", "apollo_rover", name_desc);
  this->declare_parameter<double>("max_speed", 1.0, speed_desc);
  this->declare_parameter<double>("update_rate", 2.0, rate_desc);
  this->declare_parameter<bool>("enabled", true, enabled_desc);

  // 3. Read initial values
  robot_name_ = this->get_parameter("robot_name").as_string();
  max_speed_ = this->get_parameter("max_speed").as_double();
  update_rate_ = this->get_parameter("update_rate").as_double();
  if (update_rate_ < 0.5 || update_rate_ > 20.0) {
    RCLCPP_WARN(
      this->get_logger(),
      "Initial update_rate %.2f out of bounds [0.5, 20.0]; falling back to 2.0 Hz.",
      update_rate_);
    update_rate_ = 2.0;
  }
  enabled_ = this->get_parameter("enabled").as_bool();

  // 4. Register dynamic parameter validation callback
  param_callback_handle_ = this->add_on_set_parameters_callback(
    std::bind(&ConfigurableRobotNode::on_parameters_changed, this, std::placeholders::_1));

  // 5. Create loop timer
  auto period = std::chrono::duration<double>(1.0 / update_rate_);
  timer_ = this->create_wall_timer(
    std::chrono::duration_cast<std::chrono::nanoseconds>(period),
    std::bind(&ConfigurableRobotNode::loop_callback, this));

  RCLCPP_INFO(this->get_logger(), "==================================================");
  RCLCPP_INFO(this->get_logger(), "Configurable Robot Node started (C++):");
  RCLCPP_INFO(this->get_logger(), "  * robot_name  : %s", robot_name_.c_str());
  RCLCPP_INFO(this->get_logger(), "  * max_speed   : %.2f m/s", max_speed_);
  RCLCPP_INFO(this->get_logger(), "  * update_rate : %.1f Hz", update_rate_);
  RCLCPP_INFO(this->get_logger(), "  * enabled     : %s", enabled_ ? "true" : "false");
  RCLCPP_INFO(this->get_logger(), "==================================================");
}

void ConfigurableRobotNode::loop_callback()
{
  if (!enabled_) {
    RCLCPP_WARN(this->get_logger(), "[%s] Robot is currently DISABLED (enabled=false).", robot_name_.c_str());
    return;
  }
  RCLCPP_INFO(this->get_logger(),
    "[%s] Operating nominal: Max speed limit = %.2f m/s @ %.1f Hz",
    robot_name_.c_str(), max_speed_, update_rate_);
}

rcl_interfaces::msg::SetParametersResult ConfigurableRobotNode::on_parameters_changed(
  const std::vector<rclcpp::Parameter> & params)
{
  rcl_interfaces::msg::SetParametersResult result;
  result.successful = true;

  bool has_max_speed = false;
  double new_max_speed = max_speed_;
  bool has_update_rate = false;
  double new_update_rate = update_rate_;
  bool has_enabled = false;
  bool new_enabled = enabled_;
  bool has_robot_name = false;
  std::string new_robot_name = robot_name_;

  for (const auto & param : params) {
    if (param.get_name() == "max_speed") {
      double val = param.as_double();
      if (val < 0.1 || val > 3.0) {
        result.successful = false;
        result.reason = "max_speed must be between 0.1 and 3.0 m/s";
        RCLCPP_ERROR(this->get_logger(), "%s (received %.2f)", result.reason.c_str(), val);
        return result;
      }
      has_max_speed = true;
      new_max_speed = val;
    } else if (param.get_name() == "update_rate") {
      double val = param.as_double();
      if (val < 0.5 || val > 20.0) {
        result.successful = false;
        result.reason = "update_rate must be between 0.5 and 20.0 Hz";
        RCLCPP_ERROR(this->get_logger(), "%s (received %.1f)", result.reason.c_str(), val);
        return result;
      }
      has_update_rate = true;
      new_update_rate = val;
    } else if (param.get_name() == "enabled") {
      has_enabled = true;
      new_enabled = param.as_bool();
    } else if (param.get_name() == "robot_name") {
      has_robot_name = true;
      new_robot_name = param.as_string();
    }
  }

  if (has_max_speed) {
    max_speed_ = new_max_speed;
    RCLCPP_INFO(this->get_logger(), "Dynamically updated max_speed to %.2f m/s", max_speed_);
  }
  if (has_update_rate) {
    update_rate_ = new_update_rate;
    timer_->cancel();
    auto period = std::chrono::duration<double>(1.0 / update_rate_);
    timer_ = this->create_wall_timer(
      std::chrono::duration_cast<std::chrono::nanoseconds>(period),
      std::bind(&ConfigurableRobotNode::loop_callback, this));
    RCLCPP_INFO(this->get_logger(), "Dynamically adjusted update_rate to %.1f Hz", update_rate_);
  }
  if (has_enabled) {
    enabled_ = new_enabled;
    RCLCPP_WARN(this->get_logger(), "Robot master state switched to %s", enabled_ ? "ENABLED" : "DISABLED");
  }
  if (has_robot_name) {
    robot_name_ = new_robot_name;
    RCLCPP_INFO(this->get_logger(), "Robot renamed to '%s'", robot_name_.c_str());
  }
  return result;
}

}  // namespace ros2_learning_parameters

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<ros2_learning_parameters::ConfigurableRobotNode>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
