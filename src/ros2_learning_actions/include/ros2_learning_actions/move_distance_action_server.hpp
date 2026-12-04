/**
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#pragma once

#include <memory>
#include <mutex>
#include <thread>
#include "rclcpp/rclcpp.hpp"
#include "rclcpp_action/rclcpp_action.hpp"
#include "ros2_learning_interfaces/action/move_distance.hpp"

namespace ros2_learning_actions
{

using MoveDistance = ros2_learning_interfaces::action::MoveDistance;
using GoalHandleMoveDistance = rclcpp_action::ServerGoalHandle<MoveDistance>;

class MoveDistanceActionServer : public rclcpp::Node
{
public:
  MoveDistanceActionServer();
  ~MoveDistanceActionServer() override;

private:
  rclcpp_action::GoalResponse handle_goal(
    const rclcpp_action::GoalUUID & uuid,
    std::shared_ptr<const MoveDistance::Goal> goal);

  rclcpp_action::CancelResponse handle_cancel(
    const std::shared_ptr<GoalHandleMoveDistance> goal_handle);

  void handle_accepted(const std::shared_ptr<GoalHandleMoveDistance> goal_handle);

  void execute(const std::shared_ptr<GoalHandleMoveDistance> goal_handle);

  rclcpp_action::Server<MoveDistance>::SharedPtr action_server_;
  std::mutex thread_mutex_;
  std::thread execution_thread_;
};

}  // namespace ros2_learning_actions
