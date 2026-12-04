/**
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#pragma once

#include <atomic>
#include <memory>
#include <mutex>
#include <string>
#include <thread>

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
  ~MissionManagerNode() override;

private:
  void status_callback(const ros2_learning_interfaces::msg::RobotStatus::SharedPtr msg);
  void check_start_mission();
  bool set_robot_mode(const std::string & mode);
  bool execute_task_blocking(const std::string & task_name, float duration);
  bool wait_for_resume_if_estop();
  void run_mission_sequence();

  bool auto_start_;
  std::atomic<bool> mission_started_;
  std::atomic<bool> status_received_;
  std::mutex status_mutex_;
  bool last_estop_{false};
  bool last_task_aborted_by_estop_{false};
  std::string last_mode_{"IDLE"};
  std::thread mission_thread_;

  rclcpp::Subscription<ros2_learning_interfaces::msg::RobotStatus>::SharedPtr sub_status_;
  rclcpp::Client<ros2_learning_interfaces::srv::SetRobotMode>::SharedPtr cli_mode_;
  rclcpp_action::Client<ExecuteTask>::SharedPtr action_client_;
  rclcpp::TimerBase::SharedPtr timer_;
};

}  // namespace ros2_learning_capstone
