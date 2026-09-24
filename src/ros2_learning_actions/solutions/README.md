# Lesson 04 Solution: Preemptive Action Cancellation Client (Python & C++)

**Author:** Rahul Ramasamy  
- **GitHub:** [https://github.com/rahul-r-joshua](https://github.com/rahul-r-joshua)  
- **Portfolio:** [https://rahul-r-joshua.github.io/portfolio/](https://rahul-r-joshua.github.io/portfolio/)  
- **LinkedIn:** [https://www.linkedin.com/in/rahul-ramasamy-in/](https://www.linkedin.com/in/rahul-ramasamy-in/)  
- **Email:** rahul.r.joshua123@gmail.com  

---

## 🎯 Solution Overview

The Lesson 04 Challenge demonstrates **Preemptive Cooperative Action Cancellation**:
1. Connects to the `/move_distance` action server.
2. Dispatches a 10.0-meter movement goal at 1.0 m/s.
3. Monitors incoming feedback progress.
4. As soon as the reported distance reaches 4.0 meters, submits an asynchronous cancellation request (`cancel_goal_async` / `async_cancel_goal`).
5. Awaits cancellation acknowledgment and handles the terminal canceled result safely.

---

## 📂 Source Implementations

### 1. Python Solution (`solutions/cancel_client.py`)
```python
#!/usr/bin/env python3
"""
Solution to Lesson 04 Challenge:
Action Client with Preemptive Cancellation (Python).
Sends a 10.0m goal, monitors feedback, and cancels halfway (at 4.0m).

Author: Rahul Ramasamy
"""

import rclpy
from rclpy.node import Node
from rclpy.action import ActionClient
from rclpy.executors import ExternalShutdownException
from ros2_learning_interfaces.action import MoveDistance


class CancelActionClient(Node):
    def __init__(self, target_dist: float = 10.0, cancel_at: float = 4.0):
        super().__init__('cancel_action_client')
        self._action_client = ActionClient(self, MoveDistance, 'move_distance')
        self.target_dist = target_dist
        self.cancel_at = cancel_at
        self._goal_handle = None
        self._cancel_sent = False

    def start(self):
        self.get_logger().info("Waiting for action server 'move_distance'...")
        self._action_client.wait_for_server()

        goal_msg = MoveDistance.Goal()
        goal_msg.target_distance = self.target_dist
        goal_msg.speed = 1.0

        self.get_logger().info(f"Dispatching goal: {self.target_dist} m (Will cancel at {self.cancel_at} m)...")
        send_future = self._action_client.send_goal_async(
            goal_msg,
            feedback_callback=self._feedback_callback
        )
        send_future.add_done_callback(self._goal_response_callback)

    def _goal_response_callback(self, future):
        self._goal_handle = future.result()
        if not self._goal_handle.accepted:
            self.get_logger().error("Goal rejected by server.")
            return

        self.get_logger().info("Goal accepted. Tracking feedback for cancellation threshold...")
        res_future = self._goal_handle.get_result_async()
        res_future.add_done_callback(self._result_callback)

    def _feedback_callback(self, feedback_msg):
        feedback = feedback_msg.feedback
        self.get_logger().info(f"Progress: {feedback.current_distance:.2f} m")

        if feedback.current_distance >= self.cancel_at and not self._cancel_sent:
            self._cancel_sent = True
            self.get_logger().warn(f"Threshold {self.cancel_at} m reached! Sending CANCEL request...")
            cancel_future = self._goal_handle.cancel_goal_async()
            cancel_future.add_done_callback(self._cancel_response_callback)

    def _cancel_response_callback(self, future):
        cancel_response = future.result()
        if len(cancel_response.goals_canceling) > 0:
            self.get_logger().info("Cancellation request accepted by server!")
        else:
            self.get_logger().warn("Cancellation request was not accepted.")

    def _result_callback(self, future):
        res = future.result().result
        status = future.result().status
        self.get_logger().info(f"Action Completed. Final status: {status}, Message: '{res.message}'")
        rclpy.shutdown()


def main(args=None):
    rclpy.init(args=args)
    client = CancelActionClient()
    client.start()
    try:
        rclpy.spin(client)
    except (KeyboardInterrupt, ExternalShutdownException):
        pass
    finally:
        client.destroy_node()
        if rclpy.ok():
            rclpy.shutdown()


if __name__ == '__main__':
    main()
```

---

### 2. C++ Solution (`solutions/cancel_client.cpp`)
```cpp
/**
 * @file cancel_client.cpp
 * @brief Solution to Lesson 04 Challenge in C++: Action Client with Preemptive Cancellation
 * @author Rahul Ramasamy
 */

#include <chrono>
#include <future>
#include <memory>
#include <string>
#include "rclcpp/rclcpp.hpp"
#include "rclcpp_action/rclcpp_action.hpp"
#include "ros2_learning_interfaces/action/move_distance.hpp"

using MoveDistance = ros2_learning_interfaces::action::MoveDistance;
using GoalHandleMoveDistance = rclcpp_action::ClientGoalHandle<MoveDistance>;
using namespace std::chrono_literals;

class CancelActionClient : public rclcpp::Node
{
public:
  CancelActionClient(float target_dist = 10.0f, float cancel_at = 4.0f)
  : Node("cancel_action_client"), target_dist_(target_dist), cancel_at_(cancel_at), cancel_sent_(false)
  {
    client_ptr_ = rclcpp_action::create_client<MoveDistance>(this, "move_distance");
  }

  void start()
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
    send_goal_options.result_callback =
      std::bind(&CancelActionClient::result_callback, this, std::placeholders::_1);

    client_ptr_->async_send_goal(goal_msg, send_goal_options);
  }

private:
  void goal_response_callback(const GoalHandleMoveDistance::SharedPtr & goal_handle)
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

  void feedback_callback(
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

  void result_callback(const GoalHandleMoveDistance::WrappedResult & result)
  {
    std::string msg = result.result ? result.result->message : "No message";
    RCLCPP_INFO(this->get_logger(), "Action Completed. Final status: %d, Message: '%s'",
      static_cast<int>(result.code), msg.c_str());
    rclcpp::shutdown();
  }

  float target_dist_;
  float cancel_at_;
  bool cancel_sent_;
  GoalHandleMoveDistance::SharedPtr goal_handle_;
  rclcpp_action::Client<MoveDistance>::SharedPtr client_ptr_;
};

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  float target = (argc > 1) ? std::stof(argv[1]) : 10.0f;
  float cancel_at = (argc > 2) ? std::stof(argv[2]) : 4.0f;
  auto client = std::make_shared<CancelActionClient>(target, cancel_at);
  client->start();
  rclcpp::executors::MultiThreadedExecutor executor;
  executor.add_node(client);
  executor.spin();
  rclcpp::shutdown();
  return 0;
}
```

---

## 🚀 Execution Commands

### Terminal 1 — Option A: Start Action Server (Python)
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_actions move_distance_action_server
```

### Terminal 1 — Option B: Start Action Server (C++)
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_actions move_distance_action_server_cpp
```

### Terminal 2 — Option A: Run Python Cancel Solution
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_actions cancel_client_py
```

### Terminal 2 — Option B: Run C++ Cancel Solution
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_actions cancel_client_cpp
```

---

⬅️ **Back to:** [Lesson 04: Actions & Navigation](../README.md)
