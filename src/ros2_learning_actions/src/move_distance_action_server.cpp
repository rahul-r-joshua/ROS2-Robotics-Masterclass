/**
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#include <chrono>
#include <thread>
#include "ros2_learning_actions/move_distance_action_server.hpp"

namespace ros2_learning_actions
{

MoveDistanceActionServer::MoveDistanceActionServer()
: Node("move_distance_action_server")
{
  using namespace std::placeholders;

  action_server_ = rclcpp_action::create_server<MoveDistance>(
    this,
    "move_distance",
    std::bind(&MoveDistanceActionServer::handle_goal, this, _1, _2),
    std::bind(&MoveDistanceActionServer::handle_cancel, this, _1),
    std::bind(&MoveDistanceActionServer::handle_accepted, this, _1));

  RCLCPP_INFO(this->get_logger(), "Action Server 'move_distance' started (C++). Waiting for goals...");
}

MoveDistanceActionServer::~MoveDistanceActionServer()
{
  std::lock_guard<std::mutex> lock(thread_mutex_);
  if (execution_thread_.joinable()) {
    execution_thread_.join();
  }
}

rclcpp_action::GoalResponse MoveDistanceActionServer::handle_goal(
  const rclcpp_action::GoalUUID & /*uuid*/,
  std::shared_ptr<const MoveDistance::Goal> goal)
{
  RCLCPP_INFO(this->get_logger(),
    "Received goal request: Target=%.2f m at Speed=%.2f m/s",
    goal->target_distance, goal->speed);

  if (goal->target_distance <= 0.0f || goal->speed <= 0.0f) {
    RCLCPP_WARN(this->get_logger(), "Rejecting goal: target_distance and speed must be positive.");
    return rclcpp_action::GoalResponse::REJECT;
  }

  RCLCPP_INFO(this->get_logger(), "Goal validated and ACCEPTED.");
  return rclcpp_action::GoalResponse::ACCEPT_AND_EXECUTE;
}

rclcpp_action::CancelResponse MoveDistanceActionServer::handle_cancel(
  const std::shared_ptr<GoalHandleMoveDistance> /*goal_handle*/)
{
  RCLCPP_WARN(this->get_logger(), "Received client request to CANCEL goal.");
  return rclcpp_action::CancelResponse::ACCEPT;
}

void MoveDistanceActionServer::handle_accepted(const std::shared_ptr<GoalHandleMoveDistance> goal_handle)
{
  std::lock_guard<std::mutex> lock(thread_mutex_);
  if (execution_thread_.joinable()) {
    execution_thread_.join();
  }
  execution_thread_ = std::thread(&MoveDistanceActionServer::execute, this, goal_handle);
}

void MoveDistanceActionServer::execute(const std::shared_ptr<GoalHandleMoveDistance> goal_handle)
{
  const auto goal = goal_handle->get_goal();
  auto feedback = std::make_shared<MoveDistance::Feedback>();
  auto result = std::make_shared<MoveDistance::Result>();

  float target_dist = goal->target_distance;
  float speed = goal->speed;
  float current_dist = 0.0f;
  float step_time = 0.25f;
  float step_distance = speed * step_time;

  RCLCPP_INFO(this->get_logger(), "Executing goal: Moving %.2f m at %.2f m/s...", target_dist, speed);

  while (current_dist < target_dist && rclcpp::ok()) {
    if (goal_handle->is_canceling()) {
      result->success = false;
      result->total_distance = current_dist;
      result->message = "Movement aborted early by user cancellation.";
      goal_handle->canceled(result);
      RCLCPP_WARN(this->get_logger(), "%s", result->message.c_str());
      return;
    }

    std::this_thread::sleep_for(std::chrono::milliseconds(250));
    current_dist += step_distance;
    if (current_dist > target_dist) {
      current_dist = target_dist;
    }

    feedback->current_distance = current_dist;
    feedback->percent_complete = (current_dist / target_dist) * 100.0f;
    goal_handle->publish_feedback(feedback);

    RCLCPP_INFO(this->get_logger(),
      "[FEEDBACK] Progress: %.2f/%.2f m (%.1f%%)",
      feedback->current_distance, target_dist, feedback->percent_complete);
  }

  if (rclcpp::ok()) {
    result->success = true;
    result->total_distance = current_dist;
    result->message = "Successfully reached target distance.";
    goal_handle->succeed(result);
    RCLCPP_INFO(this->get_logger(), "[SUCCESS] %s", result->message.c_str());
  }
}

}  // namespace ros2_learning_actions

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<ros2_learning_actions::MoveDistanceActionServer>();
  rclcpp::executors::MultiThreadedExecutor executor;
  executor.add_node(node);
  executor.spin();
  rclcpp::shutdown();
  return 0;
}
