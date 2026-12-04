# Lesson 04: ROS 2 Actions, Feedback, and Cancellation (Python & C++)

**Author:** Rahul Ramasamy  
- **GitHub:** [https://github.com/rahul-r-joshua](https://github.com/rahul-r-joshua)  
- **Portfolio:** [https://rahul-r-joshua.github.io/portfolio/](https://rahul-r-joshua.github.io/portfolio/)  
- **LinkedIn:** [https://www.linkedin.com/in/rahul-ramasamy-in/](https://www.linkedin.com/in/rahul-ramasamy-in/)  
- **Email:** rahul.r.joshua123@gmail.com  

<div align="center">
  <img src="../../assets/gifs/lesson04_actions_navigation_hd.gif" alt="Lesson 04 Actions and Navigation Demonstration" width="100%"/>
</div>

---

## 🎯 Learning Objectives

By the end of this lesson, you will be able to:
1. Explain the architectural distinctions between **Topics** (continuous streams), **Services** (instantaneous request/response), and **Actions** (long-running goal execution).
2. Understand the three core components of an Action: **Goal**, **Feedback**, and **Result**, along with **Cooperative Cancellation**.
3. Create a unified ROS 2 package (`ros2_learning_actions`) supporting both **Python (`rclpy.action`)** and **C++ (`rclcpp_action`)**.
4. Implement an `ActionServer` that validates goal parameters, streams periodic progress feedback, and safely aborts on cancellation requests.
5. Implement an `ActionClient` that dispatches goals asynchronously, subscribes to feedback, and handles terminal results.
6. Verify seamless cross-language interoperability between Python and C++ action servers and clients.
7. Inspect and trigger actions interactively using the ROS 2 CLI (`ros2 action list`, `ros2 action info`, `ros2 action send_goal`).

---

## 🧠 Concepts

- **Action:** A goal-oriented asynchronous communication primitive designed for long-running behaviors (e.g., navigating a distance, moving a manipulator arm).
- **Goal Service:** Clients request a goal; the server accepts or rejects it.
- **Feedback Topic:** While executing, the server periodically streams incremental progress updates back to the client.
- **Result Service:** When execution terminates (succeeded, canceled, or aborted), the final outcome is returned.
- **Cancel Service:** Clients can request the server to cooperatively abort the goal before completion.

---

## 🏗️ Architecture Diagrams

### Action Protocol Lifecycle
```mermaid
sequenceDiagram
    autonumber
    actor Client as Action Client (Python / C++)
    participant Server as Action Server (move_distance)
    
    Client->>Server: 1. Send Goal {target_distance: 5.0, speed: 1.0}
    Server-->>Client: Goal Accepted
    loop During Motion Execution
        Server-->>Client: 2. Feedback {current_distance, percent_complete}
    end
    alt Normal Completion
        Server-->>Client: 3. Result {success: true, total_distance: 5.0}
    else Client Cancellation
        Client->>Server: Cancel Goal Request
        Server-->>Client: Cancel Accepted
        Server-->>Client: 3. Result {success: false, message: "Aborted early"}
    end
```

---

## 📁 Stage 1: Prerequisite Verification

Actions rely on custom action interface definitions. Confirm that `ros2_learning_interfaces` is built and available:

> [!IMPORTANT]
> **Prerequisite for Sequential Learners**
>
> If you are following the curriculum sequentially (Lesson 01 $\rightarrow$ 02 $\rightarrow$ 03 $\rightarrow$ 04), custom interfaces are formally explored in **Lesson 08**. If you backed up the reference packages in Lesson 01 (`src_backup/`), copy `ros2_learning_interfaces` into `src/` first (`cp -r ~/ros2_basics_ws/src_backup/ros2_learning_interfaces ~/ros2_basics_ws/src/`), then build the interface package before proceeding:
> ```bash
> cd ~/ros2_basics_ws
> source /opt/ros/humble/setup.bash
> colcon build --packages-select ros2_learning_interfaces
> source install/setup.bash
> ```
> *(Or if running directly on the full cloned repo, `bash scripts/build_all.sh` pre-builds all interfaces automatically).*

Verify the custom action interface:
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 interface show ros2_learning_interfaces/action/MoveDistance
```
*What this checks:* Displays the 3-part blueprint of a `MoveDistance` action: the Goal you send, the Result returned at the end, and the live Feedback updates.
*Expected Output:*
```text
# Author: Rahul Ramasamy
# Email: rahul.r.joshua123@gmail.com
# GitHub: https://github.com/rahul-r-joshua
# Portfolio: https://rahul-r-joshua.github.io/portfolio/
# Goal: Target distance to move (meters) and speed (m/s)
float32 target_distance
float32 speed
---
# Result: Final completion status and actual distance covered
bool success
float32 total_distance
string message
---
# Feedback: Periodic progress reports during movement
float32 current_distance
float32 percent_complete
```

---

## 📁 Stage 2: Package Creation & Directory Setup

Create the unified package inside your workspace `src` directory:

```bash
mkdir -p ~/ros2_basics_ws/src
cd ~/ros2_basics_ws/src
source /opt/ros/humble/setup.bash
ros2 pkg create --build-type ament_cmake ros2_learning_actions --dependencies rclcpp rclcpp_action rclpy ros2_learning_interfaces
```
*What this runs:* Creates a brand-new ROS 2 package folder named `ros2_learning_actions` with starter `package.xml`, `CMakeLists.txt`, `src/`, and `include/` files.
*Expected Output:*
```text
going to create a new package
package name: ros2_learning_actions
destination directory: /home/ajay/ros2_basics_ws/src
...
creating folder ./ros2_learning_actions
creating ./ros2_learning_actions/package.xml
creating ./ros2_learning_actions/CMakeLists.txt
```

Create required subdirectories:

```bash
cd ~/ros2_basics_ws/src/ros2_learning_actions
mkdir -p include/ros2_learning_actions
mkdir -p src
mkdir -p ros2_learning_actions
mkdir -p solutions
touch ros2_learning_actions/__init__.py
```

### Target File Inventory
```
ros2_learning_actions/
├── CMakeLists.txt
├── package.xml
├── README.md
├── include/
│   └── ros2_learning_actions/
│       ├── move_distance_action_server.hpp
│       ├── move_distance_action_client.hpp
│       └── cancel_client.hpp
├── ros2_learning_actions/
│   ├── __init__.py
│   ├── move_distance_action_server.py
│   └── move_distance_action_client.py
├── src/
│   ├── move_distance_action_server.cpp
│   └── move_distance_action_client.cpp
└── solutions/
    ├── README.md
    ├── cancel_client.py
    └── cancel_client.cpp

```

---

## 💻 Stage 3: Source Code Implementation

Follow the hands-on developer workflow: create each file with `touch`, open with `gedit`, write the complete code, save, and close.

---

### Step 3.1: Python Action Server (`ros2_learning_actions/move_distance_action_server.py`)

Create the file:
```bash
touch ~/ros2_basics_ws/src/ros2_learning_actions/ros2_learning_actions/move_distance_action_server.py
chmod +x ~/ros2_basics_ws/src/ros2_learning_actions/ros2_learning_actions/move_distance_action_server.py
gedit ~/ros2_basics_ws/src/ros2_learning_actions/ros2_learning_actions/move_distance_action_server.py &
```

Paste the complete code:
```python
#!/usr/bin/env python3
"""
Lesson 04: Move Distance Action Server (Python)
Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
"""

import time
import rclpy
from rclpy.node import Node
from rclpy.action import ActionServer, CancelResponse, GoalResponse
from rclpy.callback_groups import ReentrantCallbackGroup
from rclpy.executors import MultiThreadedExecutor, ExternalShutdownException
from ros2_learning_interfaces.action import MoveDistance


class MoveDistanceActionServer(Node):
    def __init__(self):
        super().__init__('move_distance_action_server')
        self._action_server = ActionServer(
            self,
            MoveDistance,
            'move_distance',
            execute_callback=self.execute_callback,
            goal_callback=self.goal_callback,
            cancel_callback=self.cancel_callback,
            callback_group=ReentrantCallbackGroup()
        )
        self.get_logger().info("Action Server 'move_distance' started (Python). Waiting for goals...")

    def goal_callback(self, goal_request):
        self.get_logger().info(
            f"Received goal request: Target={goal_request.target_distance} m at Speed={goal_request.speed} m/s"
        )
        if goal_request.target_distance <= 0.0 or goal_request.speed <= 0.0:
            self.get_logger().warn("Rejecting goal: target_distance and speed must be positive.")
            return GoalResponse.REJECT

        self.get_logger().info("Goal validated and ACCEPTED.")
        return GoalResponse.ACCEPT

    def cancel_callback(self, goal_handle):
        self.get_logger().warn("Received client request to CANCEL goal.")
        return CancelResponse.ACCEPT

    def execute_callback(self, goal_handle):
        target_dist = goal_handle.request.target_distance
        speed = goal_handle.request.speed
        current_dist = 0.0
        feedback_msg = MoveDistance.Feedback()
        result = MoveDistance.Result()

        self.get_logger().info(f"Executing goal: Moving {target_dist} m at {speed} m/s...")
        step_time = 0.25
        step_distance = speed * step_time

        while current_dist < target_dist:
            if goal_handle.is_cancel_requested:
                goal_handle.canceled()
                result.success = False
                result.total_distance = current_dist
                result.message = f"Movement aborted early at {current_dist:.2f} m by user cancellation."
                self.get_logger().warn(result.message)
                return result

            time.sleep(step_time)
            current_dist = min(current_dist + step_distance, target_dist)

            feedback_msg.current_distance = current_dist
            feedback_msg.percent_complete = (current_dist / target_dist) * 100.0
            goal_handle.publish_feedback(feedback_msg)
            self.get_logger().info(
                f"[FEEDBACK] Progress: {feedback_msg.current_distance:.2f}/{target_dist:.2f} m "
                f"({feedback_msg.percent_complete:.1f}%)"
            )

        goal_handle.succeed()
        result.success = True
        result.total_distance = current_dist
        result.message = f"Successfully reached target distance of {current_dist:.2f} meters."
        self.get_logger().info(f"[SUCCESS] {result.message}")
        return result


def main(args=None):
    rclpy.init(args=args)
    server = MoveDistanceActionServer()
    executor = MultiThreadedExecutor()
    executor.add_node(server)
    try:
        executor.spin()
    except (KeyboardInterrupt, ExternalShutdownException):
        pass
    finally:
        server.destroy_node()
        if rclpy.ok():
            rclpy.shutdown()


if __name__ == '__main__':
    main()
```

---

### Step 3.2: C++ Action Server (`include/` and `src/`)

#### Step 3.2.1: Header File (`include/ros2_learning_actions/move_distance_action_server.hpp`)

Create the header file:
```bash
touch ~/ros2_basics_ws/src/ros2_learning_actions/include/ros2_learning_actions/move_distance_action_server.hpp
gedit ~/ros2_basics_ws/src/ros2_learning_actions/include/ros2_learning_actions/move_distance_action_server.hpp &
```

Paste the complete header code:
```cpp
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
```

---

#### Step 3.2.2: Implementation File (`src/move_distance_action_server.cpp`)

Create the implementation file:
```bash
touch ~/ros2_basics_ws/src/ros2_learning_actions/src/move_distance_action_server.cpp
gedit ~/ros2_basics_ws/src/ros2_learning_actions/src/move_distance_action_server.cpp &
```

Paste the complete implementation code:
```cpp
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
```

---

### Step 3.3: Python Action Client (`ros2_learning_actions/move_distance_action_client.py`)

Create the file:
```bash
touch ~/ros2_basics_ws/src/ros2_learning_actions/ros2_learning_actions/move_distance_action_client.py
chmod +x ~/ros2_basics_ws/src/ros2_learning_actions/ros2_learning_actions/move_distance_action_client.py
gedit ~/ros2_basics_ws/src/ros2_learning_actions/ros2_learning_actions/move_distance_action_client.py &
```

Paste the complete code:
```python
#!/usr/bin/env python3
"""
Lesson 04: Move Distance Action Client
Sends goal to 'move_distance', streams feedback, and prints final result.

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


class MoveDistanceActionClient(Node):
    def __init__(self):
        super().__init__('move_distance_action_client')
        self._action_client = ActionClient(self, MoveDistance, 'move_distance')
        self._goal_handle = None
        self.is_done = False

    def send_goal(self, target_distance: float = 5.0, speed: float = 1.0):
        self.get_logger().info("Waiting for action server 'move_distance'...")
        if not self._action_client.wait_for_server(timeout_sec=5.0):
            self.get_logger().error("Action server not available!")
            self.is_done = True
            return False

        goal_msg = MoveDistance.Goal()
        goal_msg.target_distance = float(target_distance)
        goal_msg.speed = float(speed)

        self.get_logger().info(f"Sending goal: {goal_msg.target_distance} m at {goal_msg.speed} m/s")

        send_goal_future = self._action_client.send_goal_async(
            goal_msg,
            feedback_callback=self.feedback_callback
        )
        send_goal_future.add_done_callback(self.goal_response_callback)
        return True

    def goal_response_callback(self, future):
        self._goal_handle = future.result()
        if not self._goal_handle.accepted:
            self.get_logger().error("Goal was REJECTED by server!")
            self.is_done = True
            return

        self.get_logger().info("Goal ACCEPTED by server, awaiting result...")
        get_result_future = self._goal_handle.get_result_async()
        get_result_future.add_done_callback(self.get_result_callback)

    def feedback_callback(self, feedback_msg):
        feedback = feedback_msg.feedback
        self.get_logger().info(
            f"[CLIENT FEEDBACK] Current Distance: {feedback.current_distance:.2f} m "
            f"({feedback.percent_complete:.1f}%)"
        )

    def get_result_callback(self, future):
        result = future.result().result
        status = future.result().status
        self.get_logger().info("==================================================")
        self.get_logger().info(f"Goal Finished with status code: {status}")
        self.get_logger().info(f"Success: {result.success}")
        self.get_logger().info(f"Total Distance: {result.total_distance:.2f} m")
        self.get_logger().info(f"Message: {result.message}")
        self.get_logger().info("==================================================")
        self.is_done = True


def main(args=None):
    rclpy.init(args=args)
    client = MoveDistanceActionClient()

    try:
        cli_args = remove_ros_args(sys.argv)
        dist = float(cli_args[1]) if len(cli_args) > 1 else 5.0
        spd = float(cli_args[2]) if len(cli_args) > 2 else 1.0
    except ValueError:
        client.get_logger().error("Invalid numerical argument. Usage: ros2 run ros2_learning_actions move_distance_action_client [distance] [speed]")
        client.destroy_node()
        rclpy.shutdown()
        return

    client.send_goal(dist, spd)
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

### Step 3.4: C++ Action Client (`include/` and `src/`)

#### Step 3.4.1: Header File (`include/ros2_learning_actions/move_distance_action_client.hpp`)

Create the header file:
```bash
touch ~/ros2_basics_ws/src/ros2_learning_actions/include/ros2_learning_actions/move_distance_action_client.hpp
gedit ~/ros2_basics_ws/src/ros2_learning_actions/include/ros2_learning_actions/move_distance_action_client.hpp &
```

Paste the complete header code:
```cpp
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
```

---

#### Step 3.4.2: Implementation File (`src/move_distance_action_client.cpp`)

Create the implementation file:
```bash
touch ~/ros2_basics_ws/src/ros2_learning_actions/src/move_distance_action_client.cpp
gedit ~/ros2_basics_ws/src/ros2_learning_actions/src/move_distance_action_client.cpp &
```

Paste the complete implementation code:
```cpp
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
```

---

## ⚙️ Stage 4: Package Metadata & Build Configuration

### Step 4.1: `package.xml`
Create/edit `package.xml`:
```bash
gedit ~/ros2_basics_ws/src/ros2_learning_actions/package.xml &
```

Paste the complete content:
```xml
<?xml version="1.0"?>
<?xml-model href="http://download.ros.org/schema/package_format3.xsd" schematypens="http://www.w3.org/2001/XMLSchema"?>
<!--
  Author: Rahul Ramasamy
  Email: rahul.r.joshua123@gmail.com
  GitHub: https://github.com/rahul-r-joshua
  Portfolio: https://rahul-r-joshua.github.io/portfolio/
-->
<package format="3">
  <name>ros2_learning_actions</name>
  <version>1.0.0</version>
  <description>Lesson 04: ROS 2 Actions, Goal, Feedback, and Cancellation (Python &amp; C++)</description>
  <maintainer email="rahul.r.joshua123@gmail.com">Rahul Ramasamy</maintainer>
  <license>MIT</license>
  <author email="rahul.r.joshua123@gmail.com">Rahul Ramasamy</author>

  <buildtool_depend>ament_cmake</buildtool_depend>
  <buildtool_depend>ament_cmake_python</buildtool_depend>

  <depend>rclcpp</depend>
  <depend>rclcpp_action</depend>
  <depend>rclpy</depend>
  <depend>ros2_learning_interfaces</depend>

  <export>
    <build_type>ament_cmake</build_type>
  </export>
</package>
```

---

### Step 4.2: `CMakeLists.txt`
Create/edit `CMakeLists.txt`:
```bash
gedit ~/ros2_basics_ws/src/ros2_learning_actions/CMakeLists.txt &
```

Paste the complete content:
```cmake
# Author: Rahul Ramasamy
# Email: rahul.r.joshua123@gmail.com
# GitHub: https://github.com/rahul-r-joshua
# Portfolio: https://rahul-r-joshua.github.io/portfolio/

cmake_minimum_required(VERSION 3.8)
project(ros2_learning_actions)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(ament_cmake_python REQUIRED)
find_package(rclcpp REQUIRED)
find_package(rclcpp_action REQUIRED)
find_package(rclpy REQUIRED)
find_package(ros2_learning_interfaces REQUIRED)

include_directories(include)

# Install Python package module
ament_python_install_package(${PROJECT_NAME})

# Install Python executables
install(PROGRAMS
  ${PROJECT_NAME}/move_distance_action_server.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME move_distance_action_server
)
install(PROGRAMS
  ${PROJECT_NAME}/move_distance_action_server.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME move_distance_action_server_py
)
install(PROGRAMS
  ${PROJECT_NAME}/move_distance_action_client.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME move_distance_action_client
)
install(PROGRAMS
  ${PROJECT_NAME}/move_distance_action_client.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME move_distance_action_client_py
)

# C++ Executables
add_executable(move_distance_action_server_cpp src/move_distance_action_server.cpp)
ament_target_dependencies(move_distance_action_server_cpp
  rclcpp
  rclcpp_action
  ros2_learning_interfaces
)

add_executable(move_distance_action_client_cpp src/move_distance_action_client.cpp)
ament_target_dependencies(move_distance_action_client_cpp
  rclcpp
  rclcpp_action
  ros2_learning_interfaces
)

# Install C++ executables
install(TARGETS
  move_distance_action_server_cpp
  move_distance_action_client_cpp
  DESTINATION lib/${PROJECT_NAME}
)

install(DIRECTORY include/
  DESTINATION include
)

# Optional / Challenge Solutions (built automatically if solutions/ files are present)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/solutions/cancel_client.py")
  install(PROGRAMS
    solutions/cancel_client.py
    DESTINATION lib/${PROJECT_NAME}
    RENAME cancel_client
  )
  install(PROGRAMS
    solutions/cancel_client.py
    DESTINATION lib/${PROJECT_NAME}
    RENAME cancel_client_py
  )
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/solutions/cancel_client.cpp")
  add_executable(cancel_client_cpp solutions/cancel_client.cpp)
  ament_target_dependencies(cancel_client_cpp
    rclcpp
    rclcpp_action
    ros2_learning_interfaces
  )
  install(TARGETS cancel_client_cpp DESTINATION lib/${PROJECT_NAME})
endif()

ament_package()
```

---

## 🔨 Stage 5: Building the Workspace

Build the unified package:

```bash
cd ~/ros2_basics_ws
source /opt/ros/humble/setup.bash
colcon build --symlink-install --packages-select ros2_learning_actions
source install/setup.bash
```

Verify all executables are registered:
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 pkg executables ros2_learning_actions
```
*What this checks:* Lists every runnable Python and C++ action server/client program built inside `ros2_learning_actions`.
*Expected Output:*
```text
ros2_learning_actions cancel_client
ros2_learning_actions cancel_client_cpp
ros2_learning_actions cancel_client_py
ros2_learning_actions move_distance_action_client
ros2_learning_actions move_distance_action_client_cpp
ros2_learning_actions move_distance_action_client_py
ros2_learning_actions move_distance_action_server
ros2_learning_actions move_distance_action_server_cpp
ros2_learning_actions move_distance_action_server_py
```

---

## 🚀 Stage 6: Running & Cross-Language Verification

> [!CAUTION]
> **Run Only One Action Server at a Time**
>
> Both `move_distance_action_server_py` and `move_distance_action_server_cpp` register the `/move_distance` action. Press **`Ctrl+C`** in Terminal 1 to stop the previous server before switching between Scenarios A, B, and C — otherwise clients will warn: `Ignoring unexpected goal response. There may be more than one action server`.

### Scenario A: Python Server $\leftrightarrow$ Python Client
**Terminal 1:**
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_actions move_distance_action_server_py
```
*What this runs:* Starts the Python `/move_distance` action server so it can accept goals, stream progress every `0.25 s`, and report completion (leave running until you switch scenarios).
*Expected Output:*
```text
[INFO] [move_distance_action_server]: Action Server 'move_distance' started (Python). Waiting for goals...
[INFO] [move_distance_action_server]: Received goal request: Target=3.0 m at Speed=1.0 m/s
[INFO] [move_distance_action_server]: Goal validated and ACCEPTED.
[INFO] [move_distance_action_server]: Executing goal: Moving 3.0 m at 1.0 m/s...
[INFO] [move_distance_action_server]: [FEEDBACK] Progress: 0.25/3.00 m (8.3%)
...
[INFO] [move_distance_action_server]: [FEEDBACK] Progress: 3.00/3.00 m (100.0%)
[INFO] [move_distance_action_server]: [SUCCESS] Successfully reached target distance of 3.00 meters.
```

**Terminal 2:**
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_actions move_distance_action_client_py 3.0 1.0
```
*What this runs:* Sends a `3.0 m` goal at `1.0 m/s` from Python, prints live percentage updates, and exits with status `4` (`SUCCEEDED`).
*Expected Output:*
```text
[INFO] [move_distance_action_client]: Waiting for action server 'move_distance'...
[INFO] [move_distance_action_client]: Sending goal: 3.0 m at 1.0 m/s
[INFO] [move_distance_action_client]: Goal ACCEPTED by server, awaiting result...
[INFO] [move_distance_action_client]: [CLIENT FEEDBACK] Current Distance: 0.25 m (8.3%)
...
[INFO] [move_distance_action_client]: [CLIENT FEEDBACK] Current Distance: 3.00 m (100.0%)
[INFO] [move_distance_action_client]: ==================================================
[INFO] [move_distance_action_client]: Goal Finished with status code: 4
[INFO] [move_distance_action_client]: Success: True
[INFO] [move_distance_action_client]: Total Distance: 3.00 m
[INFO] [move_distance_action_client]: Message: Successfully reached target distance of 3.00 meters.
[INFO] [move_distance_action_client]: ==================================================
```

---

### Scenario B: C++ Server $\leftrightarrow$ C++ Client
**Terminal 1:**
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_actions move_distance_action_server_cpp
```
*What this runs:* Starts the compiled C++ `/move_distance` action server and logs each goal, feedback step, and final result.
*Expected Output:*
```text
[INFO] [move_distance_action_server]: Action Server 'move_distance' started (C++). Waiting for goals...
[INFO] [move_distance_action_server]: Received goal request: Target=4.00 m at Speed=1.50 m/s
[INFO] [move_distance_action_server]: Goal validated and ACCEPTED.
[INFO] [move_distance_action_server]: Executing goal: Moving 4.00 m at 1.50 m/s...
[INFO] [move_distance_action_server]: [FEEDBACK] Progress: 0.38/4.00 m (9.4%)
...
[INFO] [move_distance_action_server]: [FEEDBACK] Progress: 4.00/4.00 m (100.0%)
[INFO] [move_distance_action_server]: [SUCCESS] Successfully reached target distance.
```

**Terminal 2:**
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_actions move_distance_action_client_cpp 4.0 1.5
```
*What this runs:* Commands the C++ client to travel `4.0 m` at `1.5 m/s`, showing `0.38 m` per `0.25 s` step until reaching `100.0%` (`status code: 4`).
*Expected Output:*
```text
[INFO] [move_distance_action_client]: Sending goal: 4.00 m at 1.50 m/s
[INFO] [move_distance_action_client]: Goal ACCEPTED by server, awaiting result...
[INFO] [move_distance_action_client]: [CLIENT FEEDBACK] Current Distance: 0.38 m (9.4%)
...
[INFO] [move_distance_action_client]: [CLIENT FEEDBACK] Current Distance: 4.00 m (100.0%)
[INFO] [move_distance_action_client]: ==================================================
[INFO] [move_distance_action_client]: Goal Finished with status code: 4
[INFO] [move_distance_action_client]: Success: true
[INFO] [move_distance_action_client]: Total Distance: 4.00 m
[INFO] [move_distance_action_client]: Message: Successfully reached target distance.
[INFO] [move_distance_action_client]: ==================================================
```

---

### Scenario C: Cross-Language Interoperability

#### Test 1: Python Client calling C++ Server
**Terminal 1:**
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_actions move_distance_action_server_cpp
```
*What this runs:* Starts the C++ `/move_distance` server so the Python client in Terminal 2 can talk to it over ROS 2 DDS.
*Expected Output:*
```text
[INFO] [move_distance_action_server]: Action Server 'move_distance' started (C++). Waiting for goals...
[INFO] [move_distance_action_server]: Received goal request: Target=2.50 m at Speed=1.00 m/s
[INFO] [move_distance_action_server]: Goal validated and ACCEPTED.
[INFO] [move_distance_action_server]: Executing goal: Moving 2.50 m at 1.00 m/s...
[INFO] [move_distance_action_server]: [FEEDBACK] Progress: 0.25/2.50 m (10.0%)
...
[INFO] [move_distance_action_server]: [SUCCESS] Successfully reached target distance.
```

**Terminal 2:**
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_actions move_distance_action_client_py 2.5 1.0
```
*What this runs:* Sends a `2.5 m` goal from Python to the C++ server, proving Python and C++ nodes work together seamlessly.
*Expected Output:*
```text
[INFO] [move_distance_action_client]: Waiting for action server 'move_distance'...
[INFO] [move_distance_action_client]: Sending goal: 2.5 m at 1.0 m/s
[INFO] [move_distance_action_client]: Goal ACCEPTED by server, awaiting result...
[INFO] [move_distance_action_client]: [CLIENT FEEDBACK] Current Distance: 0.25 m (10.0%)
...
[INFO] [move_distance_action_client]: [CLIENT FEEDBACK] Current Distance: 2.50 m (100.0%)
[INFO] [move_distance_action_client]: ==================================================
[INFO] [move_distance_action_client]: Goal Finished with status code: 4
[INFO] [move_distance_action_client]: Success: True
[INFO] [move_distance_action_client]: Total Distance: 2.50 m
[INFO] [move_distance_action_client]: Message: Successfully reached target distance.
[INFO] [move_distance_action_client]: ==================================================
```

#### Test 2: C++ Client calling Python Server
**Terminal 1:**
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_actions move_distance_action_server_py
```
*What this runs:* Starts the Python `/move_distance` server so the C++ client in Terminal 2 can send it a goal.
*Expected Output:*
```text
[INFO] [move_distance_action_server]: Action Server 'move_distance' started (Python). Waiting for goals...
[INFO] [move_distance_action_server]: Received goal request: Target=2.5 m at Speed=1.0 m/s
[INFO] [move_distance_action_server]: Goal validated and ACCEPTED.
[INFO] [move_distance_action_server]: Executing goal: Moving 2.5 m at 1.0 m/s...
[INFO] [move_distance_action_server]: [FEEDBACK] Progress: 0.25/2.50 m (10.0%)
...
[INFO] [move_distance_action_server]: [SUCCESS] Successfully reached target distance of 2.50 meters.
```

**Terminal 2:**
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_actions move_distance_action_client_cpp 2.5 1.0
```
*What this runs:* Sends a `2.5 m` goal from C++ to the Python server and receives live feedback until `100.0%` (`status code: 4`).
*Expected Output:*
```text
[INFO] [move_distance_action_client]: Sending goal: 2.50 m at 1.00 m/s
[INFO] [move_distance_action_client]: Goal ACCEPTED by server, awaiting result...
[INFO] [move_distance_action_client]: [CLIENT FEEDBACK] Current Distance: 0.25 m (10.0%)
...
[INFO] [move_distance_action_client]: [CLIENT FEEDBACK] Current Distance: 2.50 m (100.0%)
[INFO] [move_distance_action_client]: ==================================================
[INFO] [move_distance_action_client]: Goal Finished with status code: 4
[INFO] [move_distance_action_client]: Success: true
[INFO] [move_distance_action_client]: Total Distance: 2.50 m
[INFO] [move_distance_action_client]: Message: Successfully reached target distance of 2.50 meters.
[INFO] [move_distance_action_client]: ==================================================
```

---

### Scenario D: Inspecting Actions via CLI
With the server running in Terminal 1, run each command in a new terminal:

#### 1. List Active Actions
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 action list
```
*What this checks:* Prints the names of all actions currently active on the ROS 2 network.
*Expected Output:*
```text
/move_distance
```

#### 2. Inspect Action Server & Client Graph
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 action info /move_distance
```
*What this checks:* Shows how many action servers and clients are connected to `/move_distance` and their node names.
*Expected Output:*
```text
Action: /move_distance
Action clients: 0
Action servers: 1
    /move_distance_action_server
```

#### 3. Send Goal via CLI with Live Feedback
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 action send_goal /move_distance ros2_learning_interfaces/action/MoveDistance "{target_distance: 3.0, speed: 1.0}" --feedback
```
*What this runs:* Sends a `3.0 m` goal directly from the terminal without writing a client node, streaming live feedback until `SUCCEEDED`.
*Expected Output:*
```text
Waiting for an action server to become available...
Sending goal:
     target_distance: 3.0
speed: 1.0

Goal accepted with ID: ...

Feedback:
    current_distance: 0.25
percent_complete: 8.333333015441895
...
Feedback:
    current_distance: 3.0
percent_complete: 100.0

Result:
    success: true
total_distance: 3.0
message: Successfully reached target distance of 3.00 meters.

Goal finished with status: SUCCEEDED
```

---

## ❓ Stage 7: Questions & Challenge Exercises

### Conceptual Review Questions
1. **What are the three message structures within a ROS 2 `.action` file?**
   <details>
   <summary>Click to view answer</summary>

   Goal, Result, and Feedback, separated by triple hyphens (`---`).
   </details>

2. **What does cooperative cancellation mean?**
   <details>
   <summary>Click to view answer</summary>

   The action client cannot abruptly terminate execution inside the server. Instead, it issues a cancel request. The server periodically inspects `goal_handle.is_cancel_requested` (or `is_canceling()`), performs any necessary safety cleanups, marks the goal as canceled, and returns a terminal result.
   </details>

3. **When should you choose an Action instead of a Service?**
   <details>
   <summary>Click to view answer</summary>

   Use an Action whenever an operation takes a non-trivial duration to complete, requires continuous progress feedback to the caller, or must support safe user or algorithmic preemption/cancellation.
   </details>

### Challenge: Preemptive Cancellation Client
Implement an action client that commands a 10-meter traversal, listens to incoming feedback, and automatically aborts the goal halfway through (at 4.0 meters) by issuing an asynchronous cancellation request.

---

## 💡 Stage 8: Challenge Solution

> 💡 **Solutions & Run Commands:** See [solutions/README.md](solutions/README.md) for the complete Python & C++ `cancel_client` source code, build steps, and multi-terminal execution commands.

---

## 🛠️ Stage 9: Troubleshooting Guide

| Issue | Cause | Resolution |
|---|---|---|
| `Action server not available!` | Action server is not running or domain ID mismatch. | Start the action server first; verify `ROS_DOMAIN_ID`. |
| `Goal was REJECTED by server!` | Goal validation failed (e.g. distance $\le$ 0 or speed $\le$ 0). | Provide strictly positive target distance and speed values. |
| Cancellation request ignored | Server execute loop is not checking cancellation state. | Ensure server loop checks `is_cancel_requested` / `is_canceling()` at each iteration. |
| Missing `ros2_learning_interfaces` headers / module | Interfaces package not built or sourced. | Build `ros2_learning_interfaces` first, then run `source install/setup.bash`. |

---

## 🔄 Stage 10: Curriculum Flow: Transition to Lesson 05

```mermaid
flowchart LR
    L4["Lesson 04: Actions\n(Long-Running Feedback & Cancellation)"] -->|Runtime Configuration| L5["Lesson 05: Parameters\n(Dynamic Reconfiguration & YAML)"]
```

> **Why Parameters?** Hardcoding speeds, thresholds, and dimensions into node source code requires recompilation whenever tuning is needed.
>
> In **Lesson 05**, you will learn **ROS 2 Parameters**—enabling dynamic online reconfiguration, validation callbacks, and persistent YAML configurations!

- ⬅️ **Previous Lesson:** [Lesson 03: Services & Clients](../ros2_learning_services/README.md)
- ➡️ **Next Lesson:** [Lesson 05: Dynamic Parameters & YAML](../ros2_learning_parameters/README.md)
