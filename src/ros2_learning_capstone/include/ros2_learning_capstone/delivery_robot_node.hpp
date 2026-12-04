/**
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#pragma once

#include <memory>
#include <mutex>
#include <string>
#include <thread>

#include "rclcpp/rclcpp.hpp"
#include "rclcpp_action/rclcpp_action.hpp"
#include "geometry_msgs/msg/transform_stamped.hpp"
#include "tf2_ros/transform_broadcaster.h"
#include "ros2_learning_interfaces/msg/robot_status.hpp"
#include "ros2_learning_interfaces/srv/set_robot_mode.hpp"
#include "ros2_learning_interfaces/action/execute_task.hpp"

namespace ros2_learning_capstone
{

class DeliveryRobotNode : public rclcpp::Node
{
public:
  using ExecuteTask = ros2_learning_interfaces::action::ExecuteTask;
  using GoalHandleExecuteTask = rclcpp_action::ServerGoalHandle<ExecuteTask>;

  explicit DeliveryRobotNode(const rclcpp::NodeOptions & options = rclcpp::NodeOptions());
  ~DeliveryRobotNode() override;

private:
  void publish_status();
  void publish_status_snapshot(bool drain_battery);
  void handle_mode_request(
    const std::shared_ptr<ros2_learning_interfaces::srv::SetRobotMode::Request> req,
    std::shared_ptr<ros2_learning_interfaces::srv::SetRobotMode::Response> resp);
  rclcpp_action::GoalResponse handle_goal(
    const rclcpp_action::GoalUUID & uuid,
    std::shared_ptr<const ExecuteTask::Goal> goal);
  rclcpp_action::CancelResponse handle_cancel(
    const std::shared_ptr<GoalHandleExecuteTask> goal_handle);
  void handle_accepted(const std::shared_ptr<GoalHandleExecuteTask> goal_handle);
  void execute_task(const std::shared_ptr<GoalHandleExecuteTask> goal_handle);

  std::string robot_name_;
  double movement_speed_;
  double battery_drain_rate_;

  std::mutex state_mutex_;
  std::mutex thread_mutex_;
  std::thread task_thread_;

  std::string current_mode_;
  double battery_;
  bool emergency_stop_;
  double current_x_;

  rclcpp::Publisher<ros2_learning_interfaces::msg::RobotStatus>::SharedPtr status_pub_;
  rclcpp::TimerBase::SharedPtr status_timer_;
  rclcpp::Service<ros2_learning_interfaces::srv::SetRobotMode>::SharedPtr mode_srv_;
  rclcpp_action::Server<ExecuteTask>::SharedPtr action_server_;
  std::unique_ptr<tf2_ros::TransformBroadcaster> tf_broadcaster_;
};

}  // namespace ros2_learning_capstone
