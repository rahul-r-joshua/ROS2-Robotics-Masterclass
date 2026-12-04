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
#include "rclcpp/rclcpp.hpp"
#include "rclcpp_action/rclcpp_action.hpp"
#include "ros2_learning_interfaces/action/move_distance.hpp"

namespace ros2_learning_actions
{

using MoveDistance = ros2_learning_interfaces::action::MoveDistance;
using GoalHandleMoveDistance = rclcpp_action::ClientGoalHandle<MoveDistance>;

class CancelActionClient : public rclcpp::Node
{
public:
  CancelActionClient(float target_dist = 10.0f, float cancel_at = 4.0f);
  void start();

private:
  void goal_response_callback(const GoalHandleMoveDistance::SharedPtr & goal_handle);
  void feedback_callback(
    GoalHandleMoveDistance::SharedPtr goal_handle,
    const std::shared_ptr<const MoveDistance::Feedback> feedback);
  void dispatch_cancel();
  void result_callback(const GoalHandleMoveDistance::WrappedResult & result);

  float target_dist_;
  float cancel_at_;
  std::atomic<bool> cancel_requested_;
  std::atomic<bool> cancel_sent_;
  std::mutex goal_mutex_;
  GoalHandleMoveDistance::SharedPtr goal_handle_;
  rclcpp_action::Client<MoveDistance>::SharedPtr client_ptr_;
  rclcpp::TimerBase::SharedPtr cancel_timer_;
};

}  // namespace ros2_learning_actions
