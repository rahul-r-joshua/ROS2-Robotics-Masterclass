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

```bash
mkdir -p ~/ros2_basics_ws/src/ros2_learning_actions/solutions
cd ~/ros2_basics_ws/src/ros2_learning_actions/solutions
touch cancel_client.py && chmod +x cancel_client.py
gedit cancel_client.py &
```

```python
#!/usr/bin/env python3
"""
Solution to Lesson 04 Challenge:
Action Client with Preemptive Cancellation (Python).
Sends a goal, monitors feedback, and cancels at specified threshold.

Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
"""

import sys
import rclpy
from rclpy.node import Node
from rclpy.action import ActionClient
from rclpy.executors import ExternalShutdownException
from rclpy.utilities import remove_ros_args
from ros2_learning_interfaces.action import MoveDistance


class CancelActionClient(Node):
    def __init__(self, target_dist: float = 10.0, cancel_at: float = 4.0):
        super().__init__('cancel_action_client')
        self._action_client = ActionClient(self, MoveDistance, 'move_distance')
        self.target_dist = target_dist
        self.cancel_at = cancel_at
        self._goal_handle = None
        self._cancel_sent = False
        self.is_done = False

    def start(self):
        self.get_logger().info("Waiting for action server 'move_distance'...")
        if not self._action_client.wait_for_server(timeout_sec=5.0):
            self.get_logger().error("Action server not available!")
            self.is_done = True
            return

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
            self.is_done = True
            return

        self.get_logger().info("Goal accepted. Tracking feedback for cancellation threshold...")
        res_future = self._goal_handle.get_result_async()
        res_future.add_done_callback(self._result_callback)

    def _feedback_callback(self, feedback_msg):
        feedback = feedback_msg.feedback
        self.get_logger().info(f"Progress: {feedback.current_distance:.2f} m")

        if (
            self._goal_handle is not None
            and feedback.current_distance >= self.cancel_at
            and not self._cancel_sent
        ):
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
        self.is_done = True


def main(args=None):
    rclpy.init(args=args)
    cli_args = remove_ros_args(sys.argv)
    target = float(cli_args[1]) if len(cli_args) > 1 else 10.0
    cancel_at = float(cli_args[2]) if len(cli_args) > 2 else 4.0
    client = CancelActionClient(target_dist=target, cancel_at=cancel_at)
    client.start()
    try:
        while rclpy.ok() and not client.is_done:
            rclpy.spin_once(client, timeout_sec=0.1)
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

### 2. C++ Solution (`include/ros2_learning_actions/cancel_client.hpp` & `solutions/cancel_client.cpp`)

#### 2.1 Header File (`include/ros2_learning_actions/cancel_client.hpp`)

```bash
mkdir -p ~/ros2_basics_ws/src/ros2_learning_actions/include/ros2_learning_actions
cd ~/ros2_basics_ws/src/ros2_learning_actions/include/ros2_learning_actions
touch cancel_client.hpp
gedit cancel_client.hpp &
```

```cpp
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
```

#### 2.2 Implementation File (`solutions/cancel_client.cpp`)

```bash
cd ~/ros2_basics_ws/src/ros2_learning_actions/solutions
touch cancel_client.cpp
gedit cancel_client.cpp &
```

```cpp
/**
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#include "ros2_learning_actions/cancel_client.hpp"

using namespace std::chrono_literals;

namespace ros2_learning_actions
{

CancelActionClient::CancelActionClient(float target_dist, float cancel_at)
: Node("cancel_action_client"),
  target_dist_(target_dist),
  cancel_at_(cancel_at),
  cancel_requested_(false),
  cancel_sent_(false)
{
  client_ptr_ = rclcpp_action::create_client<MoveDistance>(this, "move_distance");
  cancel_timer_ = this->create_wall_timer(
    20ms, std::bind(&CancelActionClient::dispatch_cancel, this));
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
    {
      std::lock_guard<std::mutex> lock(goal_mutex_);
      goal_handle_ = goal_handle;
    }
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

  if (feedback->current_distance >= cancel_at_ && !cancel_requested_.exchange(true)) {
    RCLCPP_WARN(this->get_logger(), "Threshold %.2f m reached! Scheduling CANCEL request...", cancel_at_);
  }
}

void CancelActionClient::dispatch_cancel()
{
  if (!cancel_requested_.load() || cancel_sent_.load()) {
    return;
  }

  GoalHandleMoveDistance::SharedPtr handle;
  {
    std::lock_guard<std::mutex> lock(goal_mutex_);
    handle = goal_handle_;
  }
  if (!handle || cancel_sent_.exchange(true)) {
    return;
  }

  if (cancel_timer_) {
    cancel_timer_->cancel();
  }

  // Called outside feedback_callback because rclcpp_action holds goal_handles_mutex_ during feedback dispatch.
  client_ptr_->async_cancel_goal(handle, [this](auto response) {
    if (response && !response->goals_canceling.empty()) {
      RCLCPP_INFO(this->get_logger(), "Cancellation request accepted by server!");
    } else {
      RCLCPP_WARN(this->get_logger(), "Cancellation request was not accepted.");
    }
  });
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
```

---

## 🚀 Execution Commands

> [!CAUTION]
> **Start Either Option A OR Option B in Terminal 1 (Not Both)**
>
> Both action servers register `/move_distance`. Run only one server in Terminal 1, then run either Python or C++ `cancel_client` in Terminal 2.

### Terminal 1 — Option A: Start Action Server (Python)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_actions move_distance_action_server
```
*What this runs:* Starts the Python `/move_distance` server, accepts the `10.0 m` goal, and stops cleanly when the client requests cancellation at `4.0 m`.
*Expected Output:*
```text
[INFO] [move_distance_action_server]: Action Server 'move_distance' started (Python). Waiting for goals...
[INFO] [move_distance_action_server]: Received goal request: Target=10.0 m at Speed=1.0 m/s
[INFO] [move_distance_action_server]: Goal validated and ACCEPTED.
[INFO] [move_distance_action_server]: Executing goal: Moving 10.0 m at 1.0 m/s...
[INFO] [move_distance_action_server]: [FEEDBACK] Progress: 0.25/10.00 m (2.5%)
...
[INFO] [move_distance_action_server]: [FEEDBACK] Progress: 4.00/10.00 m (40.0%)
[WARN] [move_distance_action_server]: Received client request to CANCEL goal.
[INFO] [move_distance_action_server]: [FEEDBACK] Progress: 4.25/10.00 m (42.5%)
[WARN] [move_distance_action_server]: Movement aborted early at 4.25 m by user cancellation.
```

### Terminal 1 — Option B: Start Action Server (C++)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_actions move_distance_action_server_cpp
```
*What this runs:* Starts the C++ `/move_distance` server, tracks the `10.00 m` goal, and aborts safely as soon as the cancel request arrives.
*Expected Output:*
```text
[INFO] [move_distance_action_server]: Action Server 'move_distance' started (C++). Waiting for goals...
[INFO] [move_distance_action_server]: Received goal request: Target=10.00 m at Speed=1.00 m/s
[INFO] [move_distance_action_server]: Goal validated and ACCEPTED.
[INFO] [move_distance_action_server]: Executing goal: Moving 10.00 m at 1.00 m/s...
[INFO] [move_distance_action_server]: [FEEDBACK] Progress: 0.25/10.00 m (2.5%)
...
[INFO] [move_distance_action_server]: [FEEDBACK] Progress: 4.00/10.00 m (40.0%)
[WARN] [move_distance_action_server]: Received client request to CANCEL goal.
[INFO] [move_distance_action_server]: [FEEDBACK] Progress: 4.25/10.00 m (42.5%)
[WARN] [move_distance_action_server]: Movement aborted early by user cancellation.
```

### Terminal 2 — Option A: Run Python Cancel Solution
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_actions cancel_client_py
```
*What this runs:* Sends a `10.0 m` goal, watches progress until `4.0 m`, triggers an automatic cancel request, and exits with status `5` (`STATUS_CANCELED`).
*Expected Output:*
```text
[INFO] [cancel_action_client]: Waiting for action server 'move_distance'...
[INFO] [cancel_action_client]: Dispatching goal: 10.0 m (Will cancel at 4.0 m)...
[INFO] [cancel_action_client]: Goal accepted. Tracking feedback for cancellation threshold...
[INFO] [cancel_action_client]: Progress: 0.25 m
...
[INFO] [cancel_action_client]: Progress: 4.00 m
[WARN] [cancel_action_client]: Threshold 4.0 m reached! Sending CANCEL request...
[INFO] [cancel_action_client]: Cancellation request accepted by server!
[INFO] [cancel_action_client]: Progress: 4.25 m
[INFO] [cancel_action_client]: Action Completed. Final status: 5, Message: 'Movement aborted early at 4.25 m by user cancellation.'
```

### Terminal 2 — Option B: Run C++ Cancel Solution
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_actions cancel_client_cpp
```
*What this runs:* Runs the C++ cancel client for a `10.00 m` goal, automatically sends a cancel request at `4.00 m`, and exits with status `5` (`STATUS_CANCELED`).
*Expected Output (with C++ server; Python server prints `'Movement aborted early at 4.25 m by user cancellation.'`):*
```text
[INFO] [cancel_action_client]: Dispatching goal: 10.00 m (Will cancel at 4.00 m)...
[INFO] [cancel_action_client]: Goal accepted. Tracking feedback for cancellation threshold...
[INFO] [cancel_action_client]: Progress: 0.25 m
...
[INFO] [cancel_action_client]: Progress: 4.00 m
[WARN] [cancel_action_client]: Threshold 4.00 m reached! Scheduling CANCEL request...
[INFO] [cancel_action_client]: Cancellation request accepted by server!
[INFO] [cancel_action_client]: Progress: 4.25 m
[INFO] [cancel_action_client]: Action Completed. Final status: 5, Message: 'Movement aborted early by user cancellation.'
```

---

⬅️ **Back to:** [Lesson 04: Actions & Navigation](../README.md)
