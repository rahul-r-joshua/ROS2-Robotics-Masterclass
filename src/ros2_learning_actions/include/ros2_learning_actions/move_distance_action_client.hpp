/**
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#pragma once

#include <memory>
#include "rclcpp/rclcpp.hpp"
#include "rclcpp_action/rclcpp_action.hpp"
#include "ros2_learning_interfaces/action/move_distance.hpp"

namespace ros2_learning_actions
{

using MoveDistance = ros2_learning_interfaces::action::MoveDistance;
using GoalHandleMoveDistance = rclcpp_action::ClientGoalHandle<MoveDistance>;

class MoveDistanceActionClient : public rclcpp::Node
{
public:
  MoveDistanceActionClient();
  void send_goal(float distance = 5.0f, float speed = 1.0f);

private:
  void goal_response_callback(const GoalHandleMoveDistance::SharedPtr & goal_handle);
  void feedback_callback(
    GoalHandleMoveDistance::SharedPtr goal_handle,
    const std::shared_ptr<const MoveDistance::Feedback> feedback);
  void result_callback(const GoalHandleMoveDistance::WrappedResult & result);

  rclcpp_action::Client<MoveDistance>::SharedPtr client_ptr_;
};

}  // namespace ros2_learning_actions
