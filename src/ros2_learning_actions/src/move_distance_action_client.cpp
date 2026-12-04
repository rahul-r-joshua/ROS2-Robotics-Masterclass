/**
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#include "ros2_learning_actions/move_distance_action_client.hpp"

using namespace std::chrono_literals;

namespace ros2_learning_actions
{

MoveDistanceActionClient::MoveDistanceActionClient()
: Node("move_distance_action_client")
{
  client_ptr_ = rclcpp_action::create_client<MoveDistance>(this, "move_distance");
}

void MoveDistanceActionClient::send_goal(float distance, float speed)
{
  if (!client_ptr_->wait_for_action_server(5s)) {
    RCLCPP_ERROR(this->get_logger(), "Action server not available after waiting!");
    rclcpp::shutdown();
    return;
  }

  auto goal_msg = MoveDistance::Goal();
  goal_msg.target_distance = distance;
  goal_msg.speed = speed;

  RCLCPP_INFO(this->get_logger(), "Sending goal: %.2f m at %.2f m/s", distance, speed);

  auto send_goal_options = rclcpp_action::Client<MoveDistance>::SendGoalOptions();
  send_goal_options.goal_response_callback =
    std::bind(&MoveDistanceActionClient::goal_response_callback, this, std::placeholders::_1);
  send_goal_options.feedback_callback =
    std::bind(&MoveDistanceActionClient::feedback_callback, this, std::placeholders::_1, std::placeholders::_2);

  client_ptr_->async_send_goal(goal_msg, send_goal_options);
}

void MoveDistanceActionClient::goal_response_callback(const GoalHandleMoveDistance::SharedPtr & goal_handle)
{
  if (!goal_handle) {
    RCLCPP_ERROR(this->get_logger(), "Goal was REJECTED by server!");
    rclcpp::shutdown();
  } else {
    RCLCPP_INFO(this->get_logger(), "Goal ACCEPTED by server, awaiting result...");
    client_ptr_->async_get_result(
      goal_handle,
      std::bind(&MoveDistanceActionClient::result_callback, this, std::placeholders::_1));
  }
}

void MoveDistanceActionClient::feedback_callback(
  GoalHandleMoveDistance::SharedPtr /*goal_handle*/,
  const std::shared_ptr<const MoveDistance::Feedback> feedback)
{
  RCLCPP_INFO(this->get_logger(),
    "[CLIENT FEEDBACK] Current Distance: %.2f m (%.1f%%)",
    feedback->current_distance, feedback->percent_complete);
}

void MoveDistanceActionClient::result_callback(const GoalHandleMoveDistance::WrappedResult & result)
{
  RCLCPP_INFO(this->get_logger(), "==================================================");
  RCLCPP_INFO(this->get_logger(), "Goal Finished with status code: %d", static_cast<int>(result.code));
  if (result.result) {
    RCLCPP_INFO(this->get_logger(), "Success: %s", result.result->success ? "true" : "false");
    RCLCPP_INFO(this->get_logger(), "Total Distance: %.2f m", result.result->total_distance);
    RCLCPP_INFO(this->get_logger(), "Message: %s", result.result->message.c_str());
  }
  RCLCPP_INFO(this->get_logger(), "==================================================");
  rclcpp::shutdown();
}

}  // namespace ros2_learning_actions

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto client = std::make_shared<ros2_learning_actions::MoveDistanceActionClient>();

  float dist = (argc > 1) ? std::stof(argv[1]) : 5.0f;
  float spd = (argc > 2) ? std::stof(argv[2]) : 1.0f;

  client->send_goal(dist, spd);
  rclcpp::spin(client);
  rclcpp::shutdown();
  return 0;
}
