/**
 * Lesson 10 Capstone: Virtual Delivery Robot (C++)
 * Simulates an autonomous delivery robot:
 * - Action Server: /robot/delivery_task (ExecuteTask.action)
 * - Service Server: /robot/set_mode (SetRobotMode.srv)
 * - Topic Publisher: /robot/status (RobotStatus.msg @ 2 Hz)
 * - Dynamic TF2 Broadcaster: 'world' -> '<robot_name>'
 * - Dynamic parameters: robot_name, movement_speed, battery_drain_rate
 *
 * Author: Rahul Ramasamy
 */

#include "ros2_learning_capstone/delivery_robot_node.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <memory>
#include <string>
#include <thread>

using namespace std::chrono_literals;

namespace ros2_learning_capstone
{

DeliveryRobotNode::DeliveryRobotNode(const rclcpp::NodeOptions & options)
: Node("delivery_robot_node", options),
  current_mode_("IDLE"),
  battery_(100.0),
  emergency_stop_(false),
  current_x_(0.0)
{
  // 1. Configurable parameters
  this->declare_parameter<std::string>("robot_name", "delivery_bot_01");
  this->declare_parameter<double>("movement_speed", 1.0);
  this->declare_parameter<double>("battery_drain_rate", 0.2);

  robot_name_ = this->get_parameter("robot_name").as_string();
  movement_speed_ = this->get_parameter("movement_speed").as_double();
  battery_drain_rate_ = this->get_parameter("battery_drain_rate").as_double();

  // 2. Topic Publisher: RobotStatus @ 2 Hz (Transient Local QoS)
  rclcpp::QoS status_qos(1);
  status_qos.transient_local().reliable();
  status_pub_ = this->create_publisher<ros2_learning_interfaces::msg::RobotStatus>(
    "/robot/status", status_qos);
  status_timer_ = this->create_wall_timer(
    500ms, std::bind(&DeliveryRobotNode::publish_status, this));

  // 3. Service Server: SetRobotMode
  mode_srv_ = this->create_service<ros2_learning_interfaces::srv::SetRobotMode>(
    "/robot/set_mode",
    std::bind(&DeliveryRobotNode::handle_mode_request, this, std::placeholders::_1, std::placeholders::_2));

  // 4. Action Server: ExecuteTask
  action_server_ = rclcpp_action::create_server<ExecuteTask>(
    this,
    "/robot/delivery_task",
    std::bind(&DeliveryRobotNode::handle_goal, this, std::placeholders::_1, std::placeholders::_2),
    std::bind(&DeliveryRobotNode::handle_cancel, this, std::placeholders::_1),
    std::bind(&DeliveryRobotNode::handle_accepted, this, std::placeholders::_1));

  // 5. TF2 Broadcaster
  tf_broadcaster_ = std::make_unique<tf2_ros::TransformBroadcaster>(*this);

  RCLCPP_INFO(
    this->get_logger(),
    "[ROBOT] Delivery Robot '%s' online in mode [%s].",
    robot_name_.c_str(), current_mode_.c_str());
}

void DeliveryRobotNode::publish_status()
{
  if (!emergency_stop_ && battery_ > 0.0) {
    battery_ = std::max(0.0, battery_ - (battery_drain_rate_ * 0.5));
  }

  auto msg = ros2_learning_interfaces::msg::RobotStatus();
  msg.robot_name = robot_name_;
  msg.battery_percentage = static_cast<float>(std::round(battery_ * 10.0) / 10.0);
  msg.mode = current_mode_;
  msg.emergency_stop = emergency_stop_;
  status_pub_->publish(msg);

  // Broadcast TF2 transform
  geometry_msgs::msg::TransformStamped t;
  t.header.stamp = this->get_clock()->now();
  t.header.frame_id = "world";
  t.child_frame_id = robot_name_;
  t.transform.translation.x = std::round(current_x_ * 1000.0) / 1000.0;
  t.transform.translation.y = 0.0;
  t.transform.translation.z = 0.0;
  t.transform.rotation.w = 1.0;
  tf_broadcaster_->sendTransform(t);
}

void DeliveryRobotNode::handle_mode_request(
  const std::shared_ptr<ros2_learning_interfaces::srv::SetRobotMode::Request> req,
  std::shared_ptr<ros2_learning_interfaces::srv::SetRobotMode::Response> resp)
{
  std::string mode = req->mode;
  std::transform(mode.begin(), mode.end(), mode.begin(), ::toupper);

  if (mode == "EMERGENCY_STOP") {
    emergency_stop_ = true;
    current_mode_ = "EMERGENCY_STOP";
    resp->success = true;
    resp->message = "EMERGENCY STOP TRIGGERED! All motion disabled.";
    RCLCPP_ERROR(this->get_logger(), "[ROBOT] %s", resp->message.c_str());
    return;
  }

  if (mode == "RESET") {
    emergency_stop_ = false;
    current_mode_ = "IDLE";
    resp->success = true;
    resp->message = "System reset to IDLE.";
    RCLCPP_INFO(this->get_logger(), "[ROBOT] %s", resp->message.c_str());
    return;
  }

  if (emergency_stop_) {
    resp->success = false;
    resp->message = "Cannot change mode while EMERGENCY STOP is engaged. Send RESET first.";
    RCLCPP_WARN(this->get_logger(), "[ROBOT] %s", resp->message.c_str());
    return;
  }

  if (mode == "IDLE" || mode == "RUNNING" || mode == "DELIVERING" || mode == "RESUME") {
    current_mode_ = (mode == "RESUME") ? "RUNNING" : mode;
    resp->success = true;
    resp->message = "Mode set to [" + current_mode_ + "].";
    RCLCPP_INFO(this->get_logger(), "[ROBOT] %s", resp->message.c_str());
  } else {
    resp->success = false;
    resp->message = "Unsupported mode: " + mode;
    RCLCPP_WARN(this->get_logger(), "[ROBOT] %s", resp->message.c_str());
  }
}

rclcpp_action::GoalResponse DeliveryRobotNode::handle_goal(
  const rclcpp_action::GoalUUID & /*uuid*/,
  std::shared_ptr<const ExecuteTask::Goal> goal)
{
  if (emergency_stop_) {
    RCLCPP_ERROR(this->get_logger(), "[ROBOT] Rejected goal: Emergency Stop is active!");
    return rclcpp_action::GoalResponse::REJECT;
  }
  if (goal->duration <= 0.0f) {
    return rclcpp_action::GoalResponse::REJECT;
  }
  return rclcpp_action::GoalResponse::ACCEPT_AND_EXECUTE;
}

rclcpp_action::CancelResponse DeliveryRobotNode::handle_cancel(
  const std::shared_ptr<GoalHandleExecuteTask> /*goal_handle*/)
{
  RCLCPP_WARN(this->get_logger(), "[ROBOT] Received mission cancellation request.");
  return rclcpp_action::CancelResponse::ACCEPT;
}

void DeliveryRobotNode::handle_accepted(const std::shared_ptr<GoalHandleExecuteTask> goal_handle)
{
  std::thread{std::bind(&DeliveryRobotNode::execute_task, this, std::placeholders::_1), goal_handle}.detach();
}

void DeliveryRobotNode::execute_task(const std::shared_ptr<GoalHandleExecuteTask> goal_handle)
{
  auto task_name = goal_handle->get_goal()->task_name;
  auto duration = goal_handle->get_goal()->duration;
  auto feedback = std::make_shared<ExecuteTask::Feedback>();
  auto result = std::make_shared<ExecuteTask::Result>();

  bool is_delivery = (task_name.find("DELIVERY") != std::string::npos ||
                      task_name.find("delivery") != std::string::npos);
  double direction = is_delivery ? 1.0 : -1.0;
  double start_x = current_x_;
  double target_x = (direction > 0.0) ? 5.0 : 0.0;

  if (direction > 0.0) {
    RCLCPP_INFO(this->get_logger(), "[ROBOT] Moving to delivery point");
  } else {
    RCLCPP_INFO(this->get_logger(), "[ROBOT] Returning to base dock");
  }

  double elapsed = 0.0;
  double step_dt = 0.25;

  try {
    while (elapsed < duration && rclcpp::ok()) {
      if (emergency_stop_) {
        result->success = false;
        result->message = "Mission task aborted due to Emergency Stop.";
        try {
          if (goal_handle->is_active()) {
            goal_handle->abort(result);
          }
        } catch (const std::exception & e) {
          RCLCPP_WARN(this->get_logger(), "[ROBOT] Exception during abort: %s", e.what());
        }
        RCLCPP_WARN(this->get_logger(), "[ROBOT] %s", result->message.c_str());
        return;
      }

      if (goal_handle->is_canceling()) {
        result->success = false;
        result->message = "Mission task canceled by client.";
        try {
          goal_handle->canceled(result);
        } catch (const std::exception & e) {
          RCLCPP_WARN(this->get_logger(), "[ROBOT] Exception during cancel: %s", e.what());
        }
        RCLCPP_WARN(this->get_logger(), "[ROBOT] %s", result->message.c_str());
        return;
      }

      std::this_thread::sleep_for(std::chrono::milliseconds(250));
      elapsed = std::min(elapsed + step_dt, static_cast<double>(duration));
      double progress_ratio = elapsed / duration;
      current_x_ = start_x + (target_x - start_x) * progress_ratio;

      int pct = static_cast<int>(std::round(progress_ratio * 100.0));
      feedback->progress = static_cast<float>(pct);
      try {
        if (goal_handle->is_active()) {
          goal_handle->publish_feedback(feedback);
        }
      } catch (const std::exception &) {}

      if (pct % 20 == 0 || pct == 100) {
        RCLCPP_INFO(this->get_logger(), "[ROBOT] Progress: %d%%", pct);
      }
    }

    if (emergency_stop_) {
      result->success = false;
      result->message = "Mission task aborted due to Emergency Stop.";
      try {
        if (goal_handle->is_active()) {
          goal_handle->abort(result);
        }
      } catch (const std::exception &) {}
      return;
    }

    if (goal_handle->is_canceling()) {
      result->success = false;
      result->message = "Mission task canceled by client.";
      try {
        goal_handle->canceled(result);
      } catch (const std::exception &) {}
      return;
    }

    if (rclcpp::ok() && goal_handle->is_active()) {
      result->success = true;
      result->message = "Task '" + task_name + "' finished successfully.";
      try {
        goal_handle->succeed(result);
      } catch (const std::exception & e) {
        RCLCPP_WARN(this->get_logger(), "[ROBOT] Exception during succeed: %s", e.what());
      }
    }
  } catch (const std::exception & e) {
    RCLCPP_ERROR(this->get_logger(), "[ROBOT] Unhandled task execution exception: %s", e.what());
  }
}

}  // namespace ros2_learning_capstone

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<ros2_learning_capstone::DeliveryRobotNode>();
  rclcpp::executors::MultiThreadedExecutor executor;
  executor.add_node(node);
  executor.spin();
  rclcpp::shutdown();
  return 0;
}
