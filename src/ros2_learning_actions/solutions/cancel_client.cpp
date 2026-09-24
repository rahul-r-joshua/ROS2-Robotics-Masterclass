#include "ros2_learning_actions/cancel_client.hpp"

using namespace std::chrono_literals;

namespace ros2_learning_actions
{

CancelActionClient::CancelActionClient(float target_dist, float cancel_at)
: Node("cancel_action_client"), target_dist_(target_dist), cancel_at_(cancel_at), cancel_sent_(false)
{
  client_ptr_ = rclcpp_action::create_client<MoveDistance>(this, "move_distance");
}

void CancelActionClient::start()
{
  if (!client_ptr_->wait_for_action_server(5s)) {
    RCLCPP_ERROR(this->get_logger(), "Action server not available!");
    rclcpp::shutdown();
    return;
  }

  auto goal_msg = MoveDistance::Goal();
  goal_msg.target_distance = target_dist_;
  goal_msg.speed = 1.0f;

  RCLCPP_INFO(this->get_logger(),
    "Dispatching goal: %.2f m (Will cancel at %.2f m)...", target_dist_, cancel_at_);

  auto send_goal_options = rclcpp_action::Client<MoveDistance>::SendGoalOptions();
  send_goal_options.goal_response_callback =
    std::bind(&CancelActionClient::goal_response_callback, this, std::placeholders::_1);
  send_goal_options.feedback_callback =
    std::bind(&CancelActionClient::feedback_callback, this, std::placeholders::_1, std::placeholders::_2);

  client_ptr_->async_send_goal(goal_msg, send_goal_options);
}

void CancelActionClient::goal_response_callback(const GoalHandleMoveDistance::SharedPtr & goal_handle)
{
  if (!goal_handle) {
    RCLCPP_ERROR(this->get_logger(), "Goal rejected by server.");
    rclcpp::shutdown();
  } else {
    goal_handle_ = goal_handle;
    RCLCPP_INFO(this->get_logger(), "Goal accepted. Tracking feedback for cancellation threshold...");
    client_ptr_->async_get_result(
      goal_handle,
      std::bind(&CancelActionClient::result_callback, this, std::placeholders::_1));
  }
}

void CancelActionClient::feedback_callback(
  GoalHandleMoveDistance::SharedPtr goal_handle,
  const std::shared_ptr<const MoveDistance::Feedback> feedback)
{
  (void)goal_handle;
  RCLCPP_INFO(this->get_logger(), "Progress: %.2f m", feedback->current_distance);

  if (feedback->current_distance >= cancel_at_ && !cancel_sent_) {
    cancel_sent_ = true;
    RCLCPP_WARN(this->get_logger(), "Threshold %.2f m reached! Sending CANCEL request...", cancel_at_);
    if (goal_handle_) {
      client_ptr_->async_cancel_goal(goal_handle_, [this](auto response) {
        if (response && response->goals_canceling.size() > 0) {
          RCLCPP_INFO(this->get_logger(), "Cancellation request accepted by server!");
        } else {
          RCLCPP_WARN(this->get_logger(), "Cancellation request was not accepted.");
        }
      });
    }
  }
}

void CancelActionClient::result_callback(const GoalHandleMoveDistance::WrappedResult & result)
{
  std::string msg = result.result ? result.result->message : "No message";
  RCLCPP_INFO(this->get_logger(), "Action Completed. Final status: %d, Message: '%s'",
    static_cast<int>(result.code), msg.c_str());
  rclcpp::shutdown();
}

}  // namespace ros2_learning_actions

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  float target = (argc > 1) ? std::stof(argv[1]) : 10.0f;
  float cancel_at = (argc > 2) ? std::stof(argv[2]) : 4.0f;
  auto client = std::make_shared<ros2_learning_actions::CancelActionClient>(target, cancel_at);
  client->start();
  rclcpp::executors::MultiThreadedExecutor executor;
  executor.add_node(client);
  executor.spin();
  rclcpp::shutdown();
  return 0;
}
