#pragma once

#include <memory>
#include <string>

#include "rclcpp/rclcpp.hpp"
#include "rclcpp_action/rclcpp_action.hpp"
#include "ros2_learning_interfaces/msg/robot_status.hpp"
#include "ros2_learning_interfaces/srv/set_robot_mode.hpp"
#include "ros2_learning_interfaces/action/execute_task.hpp"

namespace ros2_learning_capstone
{

class MissionManagerNode : public rclcpp::Node
{
public:
  using ExecuteTask = ros2_learning_interfaces::action::ExecuteTask;
  using GoalHandleExecuteTask = rclcpp_action::ClientGoalHandle<ExecuteTask>;

  explicit MissionManagerNode(const rclcpp::NodeOptions & options = rclcpp::NodeOptions());
  virtual ~MissionManagerNode() = default;

private:
  void status_callback(const ros2_learning_interfaces::msg::RobotStatus::SharedPtr msg);
  void check_start_mission();
  bool set_robot_mode(const std::string & mode);
  bool execute_task_blocking(const std::string & task_name, float duration);
  void run_mission_sequence();

  bool auto_start_;
  bool mission_started_;
  bool status_received_;

  rclcpp::Subscription<ros2_learning_interfaces::msg::RobotStatus>::SharedPtr sub_status_;
  rclcpp::Client<ros2_learning_interfaces::srv::SetRobotMode>::SharedPtr cli_mode_;
  rclcpp_action::Client<ExecuteTask>::SharedPtr action_client_;
  rclcpp::TimerBase::SharedPtr timer_;
};

}  // namespace ros2_learning_capstone
