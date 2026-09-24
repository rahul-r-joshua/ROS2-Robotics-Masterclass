/**
 * Lesson 10 Capstone: Mission Manager Node (C++)
 * Orchestrates delivery mission:
 * IDLE -> START -> MOVE TO DELIVERY POINT -> DELIVER -> RETURN -> COMPLETE
 * Monitors /robot/status and coordinates /robot/set_mode and /robot/delivery_task.
 *
 * Author: Rahul Ramasamy
 */

#include "ros2_learning_capstone/mission_manager_node.hpp"

#include <chrono>
#include <memory>
#include <string>
#include <thread>

using namespace std::chrono_literals;

namespace ros2_learning_capstone
{

MissionManagerNode::MissionManagerNode(const rclcpp::NodeOptions & options)
: Node("mission_manager_node", options), mission_started_(false), status_received_(false)
{
  this->declare_parameter<bool>("auto_start", true);
  auto_start_ = this->get_parameter("auto_start").as_bool();

  rclcpp::QoS status_qos(1);
  status_qos.transient_local().reliable();
  sub_status_ = this->create_subscription<ros2_learning_interfaces::msg::RobotStatus>(
    "/robot/status", status_qos,
    std::bind(&MissionManagerNode::status_callback, this, std::placeholders::_1));

  cli_mode_ = this->create_client<ros2_learning_interfaces::srv::SetRobotMode>(
    "/robot/set_mode");

  action_client_ = rclcpp_action::create_client<ExecuteTask>(
    this, "/robot/delivery_task");

  RCLCPP_INFO(this->get_logger(), "[MISSION] Mission Manager ready (C++). Waiting for robot telemetry...");

  if (auto_start_) {
    timer_ = this->create_wall_timer(
      1s, std::bind(&MissionManagerNode::check_start_mission, this));
  }
}

void MissionManagerNode::status_callback(const ros2_learning_interfaces::msg::RobotStatus::SharedPtr /*msg*/)
{
  status_received_ = true;
}

void MissionManagerNode::check_start_mission()
{
  if (mission_started_ || !status_received_) {
    return;
  }
  mission_started_ = true;
  timer_->cancel();

  std::thread([this]() {
    run_mission_sequence();
  }).detach();
}

bool MissionManagerNode::set_robot_mode(const std::string & mode)
{
  if (!cli_mode_->wait_for_service(3s)) {
    return false;
  }
  auto req = std::make_shared<ros2_learning_interfaces::srv::SetRobotMode::Request>();
  req->mode = mode;
  auto future = cli_mode_->async_send_request(req);
  if (future.wait_for(3s) == std::future_status::ready) {
    return future.get()->success;
  }
  return false;
}

bool MissionManagerNode::execute_task_blocking(const std::string & task_name, float duration)
{
  if (!action_client_->wait_for_action_server(5s)) {
    return false;
  }

  ExecuteTask::Goal goal;
  goal.task_name = task_name;
  goal.duration = duration;

  auto send_goal_options = rclcpp_action::Client<ExecuteTask>::SendGoalOptions();
  auto goal_future = action_client_->async_send_goal(goal, send_goal_options);
  if (goal_future.wait_for(5s) != std::future_status::ready) {
    return false;
  }

  auto goal_handle = goal_future.get();
  if (!goal_handle) {
    return false;
  }

  auto result_future = action_client_->async_get_result(goal_handle);
  if (result_future.wait_for(std::chrono::duration<float>(duration + 5.0f)) != std::future_status::ready) {
    return false;
  }

  auto wrapped_result = result_future.get();
  return (wrapped_result.code == rclcpp_action::ResultCode::SUCCEEDED &&
          wrapped_result.result->success);
}

void MissionManagerNode::run_mission_sequence()
{
  RCLCPP_INFO(this->get_logger(), "[MISSION] Starting delivery");

  // 1. Set mode to RUNNING
  if (!set_robot_mode("RUNNING")) {
    RCLCPP_ERROR(this->get_logger(), "[MISSION] Failed to set RUNNING mode. Aborting mission.");
    return;
  }

  // 2. Command robot: MOVE TO DELIVERY POINT
  RCLCPP_INFO(this->get_logger(), "[MISSION] Dispatching movement to customer delivery point...");
  bool success = execute_task_blocking("MOVE_TO_DELIVERY_POINT", 5.0f);
  if (!success) {
    RCLCPP_ERROR(this->get_logger(), "[MISSION] Delivery movement failed or was cancelled.");
    return;
  }

  // 3. Simulate package drop-off (DELIVER)
  set_robot_mode("DELIVERING");
  RCLCPP_INFO(this->get_logger(), "[MISSION] Delivery complete");
  std::this_thread::sleep_for(1s);

  // 4. Command robot: RETURN TO BASE
  set_robot_mode("RUNNING");
  RCLCPP_INFO(this->get_logger(), "[MISSION] Returning to base");
  bool return_success = execute_task_blocking("RETURN_TO_BASE", 5.0f);
  if (!return_success) {
    RCLCPP_ERROR(this->get_logger(), "[MISSION] Return leg failed or was cancelled.");
    return;
  }

  // 5. Mission Accomplished
  set_robot_mode("IDLE");
  RCLCPP_INFO(this->get_logger(), "==================================================");
  RCLCPP_INFO(this->get_logger(), "[MISSION] COMPLETE - Robot safely docked at base!");
  RCLCPP_INFO(this->get_logger(), "==================================================");
}

}  // namespace ros2_learning_capstone

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<ros2_learning_capstone::MissionManagerNode>();
  rclcpp::executors::MultiThreadedExecutor executor;
  executor.add_node(node);
  executor.spin();
  rclcpp::shutdown();
  return 0;
}
