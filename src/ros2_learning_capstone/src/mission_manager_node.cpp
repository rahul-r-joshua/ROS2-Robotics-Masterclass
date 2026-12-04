/**
 * Lesson 10 Capstone: Mission Manager Node (C++)
 * Orchestrates delivery mission:
 * IDLE -> START -> MOVE TO DELIVERY POINT -> DELIVER -> RETURN -> COMPLETE
 * Monitors /robot/status and coordinates /robot/set_mode and /robot/delivery_task.
 *
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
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

MissionManagerNode::~MissionManagerNode()
{
  if (mission_thread_.joinable()) {
    mission_thread_.join();
  }
}

void MissionManagerNode::status_callback(const ros2_learning_interfaces::msg::RobotStatus::SharedPtr msg)
{
  {
    std::lock_guard<std::mutex> lock(status_mutex_);
    last_estop_ = msg->emergency_stop;
    last_mode_ = msg->mode;
  }
  status_received_.store(true);
}

void MissionManagerNode::check_start_mission()
{
  if (!status_received_.load() || mission_started_.exchange(true)) {
    return;
  }
  timer_->cancel();

  mission_thread_ = std::thread(&MissionManagerNode::run_mission_sequence, this);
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
  last_task_aborted_by_estop_ = false;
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
    std::lock_guard<std::mutex> lock(status_mutex_);
    last_task_aborted_by_estop_ = last_estop_;
    return false;
  }

  auto result_future = action_client_->async_get_result(goal_handle);
  if (result_future.wait_for(std::chrono::duration<float>(duration + 5.0f)) != std::future_status::ready) {
    return false;
  }

  auto wrapped_result = result_future.get();
  bool ok = (wrapped_result.code == rclcpp_action::ResultCode::SUCCEEDED &&
             wrapped_result.result && wrapped_result.result->success);
  if (!ok && wrapped_result.result &&
      wrapped_result.result->message.find("Emergency Stop") != std::string::npos)
  {
    last_task_aborted_by_estop_ = true;
  }
  return ok;
}

bool MissionManagerNode::wait_for_resume_if_estop()
{
  bool estop = false;
  {
    std::lock_guard<std::mutex> lock(status_mutex_);
    estop = last_estop_;
  }
  if (!last_task_aborted_by_estop_ && !estop) {
    return false;
  }
  RCLCPP_WARN(
    this->get_logger(),
    "[MISSION] Interrupted by Emergency Stop. Waiting for RESET + RESUME (mode=RUNNING)...");
  while (rclcpp::ok()) {
    bool cur_estop = true;
    std::string cur_mode;
    {
      std::lock_guard<std::mutex> lock(status_mutex_);
      cur_estop = last_estop_;
      cur_mode = last_mode_;
    }
    if (!cur_estop && cur_mode == "RUNNING") {
      RCLCPP_INFO(this->get_logger(), "[MISSION] Emergency Stop cleared and RUNNING received. Resuming mission...");
      return true;
    }
    std::this_thread::sleep_for(250ms);
  }
  return false;
}

void MissionManagerNode::run_mission_sequence()
{
  RCLCPP_INFO(this->get_logger(), "[MISSION] Starting delivery");

  // 1. Set mode to RUNNING
  if (!set_robot_mode("RUNNING")) {
    RCLCPP_ERROR(this->get_logger(), "[MISSION] Failed to set RUNNING mode. Aborting mission.");
    return;
  }

  // 2. Command robot: MOVE TO DELIVERY POINT (retrying if resumed after E-Stop)
  while (rclcpp::ok()) {
    RCLCPP_INFO(this->get_logger(), "[MISSION] Dispatching movement to customer delivery point...");
    if (execute_task_blocking("MOVE_TO_DELIVERY_POINT", 5.0f)) {
      break;
    }
    if (!wait_for_resume_if_estop()) {
      RCLCPP_ERROR(this->get_logger(), "[MISSION] Delivery movement failed or was cancelled.");
      return;
    }
  }
  if (!rclcpp::ok()) {
    return;
  }

  // 3. Simulate package drop-off (DELIVER)
  set_robot_mode("DELIVERING");
  RCLCPP_INFO(this->get_logger(), "[MISSION] Delivery complete");
  std::this_thread::sleep_for(1s);
  if (!rclcpp::ok()) {
    return;
  }

  // 4. Command robot: RETURN TO BASE (retrying if resumed after E-Stop)
  set_robot_mode("RUNNING");
  while (rclcpp::ok()) {
    RCLCPP_INFO(this->get_logger(), "[MISSION] Returning to base");
    if (execute_task_blocking("RETURN_TO_BASE", 5.0f)) {
      break;
    }
    if (!wait_for_resume_if_estop()) {
      RCLCPP_ERROR(this->get_logger(), "[MISSION] Return leg failed or was cancelled.");
      return;
    }
  }
  if (!rclcpp::ok()) {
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
