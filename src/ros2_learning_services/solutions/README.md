# Lesson 03 Solution: Safe Mode Sequence Client (Python & C++)

**Author:** Rahul Ramasamy  
- **GitHub:** [https://github.com/rahul-r-joshua](https://github.com/rahul-r-joshua)  
- **Portfolio:** [https://rahul-r-joshua.github.io/portfolio/](https://rahul-r-joshua.github.io/portfolio/)  
- **LinkedIn:** [https://www.linkedin.com/in/rahul-ramasamy-in/](https://www.linkedin.com/in/rahul-ramasamy-in/)  
- **Email:** rahul.r.joshua123@gmail.com  

---

## 🎯 Solution Purpose

This challenge solution implements an automated state machine client that validates the complete robot mode lifecycle across multiple ROS 2 services (`example_interfaces/srv/SetBool` and `example_interfaces/srv/Trigger`):
1. **Defensive Service Discovery:** Probes the DDS network to ensure `/robot/set_run_mode`, `/robot/pause_mode`, `/robot/resume_mode`, and `/robot/reset_mode` are all registered before sending requests.
2. **Complete Transition Sequence:**
   - Step 1: `RESET` $\to$ State becomes `IDLE`.
   - Step 2: `START` (True) $\to$ State becomes `RUNNING`.
   - Step 3: `PAUSE` $\to$ State becomes `PAUSED`.
   - Step 4: `RESUME` $\to$ State becomes `RUNNING`.
   - Step 5: `STOP` (False) $\to$ State becomes `STOPPED`.
   - Step 6: Validates defensive rejection when attempting an invalid `START` directly from `STOPPED` without an intermediate `RESET`.

---

## 📂 Source Code Implementation

### 1. Python Solution (`solutions/safe_mode_client.py`)

```bash
mkdir -p ~/ros2_basics_ws/src/ros2_learning_services/solutions
cd ~/ros2_basics_ws/src/ros2_learning_services/solutions
touch safe_mode_client.py && chmod +x safe_mode_client.py
gedit safe_mode_client.py &
```

```python
#!/usr/bin/env python3
"""
Solution to Lesson 03 Challenge:
Automated Safe Mode Client that validates state transitions and handles invalid commands.

Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
"""

import rclpy
from rclpy.executors import ExternalShutdownException
from rclpy.node import Node
from example_interfaces.srv import SetBool, Trigger


class SafeModeSequenceClient(Node):
    def __init__(self):
        super().__init__('safe_mode_sequence_client')
        self.cli_set_mode = self.create_client(SetBool, '/robot/set_run_mode')
        self.cli_pause = self.create_client(Trigger, '/robot/pause_mode')
        self.cli_resume = self.create_client(Trigger, '/robot/resume_mode')
        self.cli_reset = self.create_client(Trigger, '/robot/reset_mode')

    def wait_for_all_services(self, timeout: float = 3.0) -> bool:
        services = [
            (self.cli_set_mode, '/robot/set_run_mode'),
            (self.cli_pause, '/robot/pause_mode'),
            (self.cli_resume, '/robot/resume_mode'),
            (self.cli_reset, '/robot/reset_mode'),
        ]
        for cli, name in services:
            if not cli.wait_for_service(timeout_sec=timeout):
                self.get_logger().error(f"Service {name} not available!")
                return False
        return True

    def call_set_mode(self, activate: bool):
        req = SetBool.Request()
        req.data = activate
        future = self.cli_set_mode.call_async(req)
        rclpy.spin_until_future_complete(self, future)
        return future.result()

    def call_trigger(self, client):
        req = Trigger.Request()
        future = client.call_async(req)
        rclpy.spin_until_future_complete(self, future)
        return future.result()

    def _log_step(self, label: str, res):
        if res is None:
            self.get_logger().error(f"    {label} failed (no response).")
            return False
        self.get_logger().info(f"    Result: {res.message}")
        return True

    def run_sequence(self):
        self.get_logger().info("Starting automated state machine verification sequence...")

        steps = [
            ("--> Step 1: Sending RESET...", lambda: self.call_trigger(self.cli_reset)),
            ("--> Step 2: Sending START (True)...", lambda: self.call_set_mode(True)),
            ("--> Step 3: Sending PAUSE...", lambda: self.call_trigger(self.cli_pause)),
            ("--> Step 4: Sending RESUME...", lambda: self.call_trigger(self.cli_resume)),
            ("--> Step 5: Sending STOP (False)...", lambda: self.call_set_mode(False)),
        ]
        for label, action in steps:
            self.get_logger().info(label)
            if not self._log_step(label, action()):
                return

        # Step 6: Test Invalid Direct START from STOPPED
        self.get_logger().info("--> Step 6: Testing defensive error handling (START from STOPPED)...")
        res = self.call_set_mode(True)
        if res is None:
            self.get_logger().error("    [FAILED] No response received for invalid transition test.")
        elif not res.success:
            self.get_logger().info(f"    [PASSED] Server correctly rejected invalid transition: {res.message}")
        else:
            self.get_logger().error("    [FAILED] Server erroneously accepted invalid transition!")


def main(args=None):
    rclpy.init(args=args)
    client = SafeModeSequenceClient()
    try:
        if client.wait_for_all_services():
            client.run_sequence()
    except (KeyboardInterrupt, ExternalShutdownException):
        pass
    finally:
        try:
            client.destroy_node()
        except Exception:
            pass
        if rclpy.ok():
            rclpy.shutdown()


if __name__ == '__main__':
    main()
```

---

### 2. C++ Solution

#### Header File (`include/ros2_learning_services/safe_mode_client.hpp`)

```bash
mkdir -p ~/ros2_basics_ws/src/ros2_learning_services/include/ros2_learning_services
cd ~/ros2_basics_ws/src/ros2_learning_services/include/ros2_learning_services
touch safe_mode_client.hpp
gedit safe_mode_client.hpp &
```

```cpp
/**
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#pragma once

#include <chrono>
#include <memory>
#include "rclcpp/rclcpp.hpp"
#include "example_interfaces/srv/set_bool.hpp"
#include "example_interfaces/srv/trigger.hpp"

namespace ros2_learning_services
{

class SafeModeSequenceClient : public rclcpp::Node
{
public:
  SafeModeSequenceClient();
  bool wait_for_all_services(std::chrono::seconds timeout = std::chrono::seconds(3));
  void run_sequence();

private:
  rclcpp::Client<example_interfaces::srv::SetBool>::SharedPtr cli_set_mode_;
  rclcpp::Client<example_interfaces::srv::Trigger>::SharedPtr cli_pause_;
  rclcpp::Client<example_interfaces::srv::Trigger>::SharedPtr cli_resume_;
  rclcpp::Client<example_interfaces::srv::Trigger>::SharedPtr cli_reset_;
};

}  // namespace ros2_learning_services
```

#### Implementation File (`solutions/safe_mode_client.cpp`)

```bash
mkdir -p ~/ros2_basics_ws/src/ros2_learning_services/solutions
cd ~/ros2_basics_ws/src/ros2_learning_services/solutions
touch safe_mode_client.cpp
gedit safe_mode_client.cpp &
```

```cpp
/**
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#include "ros2_learning_services/safe_mode_client.hpp"

using namespace std::chrono_literals;

namespace ros2_learning_services
{

SafeModeSequenceClient::SafeModeSequenceClient()
: Node("safe_mode_sequence_client")
{
  cli_set_mode_ = this->create_client<example_interfaces::srv::SetBool>("/robot/set_run_mode");
  cli_pause_ = this->create_client<example_interfaces::srv::Trigger>("/robot/pause_mode");
  cli_resume_ = this->create_client<example_interfaces::srv::Trigger>("/robot/resume_mode");
  cli_reset_ = this->create_client<example_interfaces::srv::Trigger>("/robot/reset_mode");
}

bool SafeModeSequenceClient::wait_for_all_services(std::chrono::seconds timeout)
{
  if (!cli_set_mode_->wait_for_service(timeout)) return false;
  if (!cli_pause_->wait_for_service(timeout)) return false;
  if (!cli_resume_->wait_for_service(timeout)) return false;
  if (!cli_reset_->wait_for_service(timeout)) return false;
  return true;
}

void SafeModeSequenceClient::run_sequence()
{
  RCLCPP_INFO(this->get_logger(), "Starting automated state machine verification sequence (C++)...");

  // Step 1: RESET
  RCLCPP_INFO(this->get_logger(), "--> Step 1: Sending RESET...");
  auto req_reset = std::make_shared<example_interfaces::srv::Trigger::Request>();
  auto fut_reset = cli_reset_->async_send_request(req_reset);
  if (rclcpp::spin_until_future_complete(this->get_node_base_interface(), fut_reset) == rclcpp::FutureReturnCode::SUCCESS) {
    RCLCPP_INFO(this->get_logger(), "    Result: %s", fut_reset.get()->message.c_str());
  } else {
    RCLCPP_ERROR(this->get_logger(), "    RESET service call failed.");
    return;
  }

  // Step 2: START
  RCLCPP_INFO(this->get_logger(), "--> Step 2: Sending START (True)...");
  auto req_start = std::make_shared<example_interfaces::srv::SetBool::Request>();
  req_start->data = true;
  auto fut_start = cli_set_mode_->async_send_request(req_start);
  if (rclcpp::spin_until_future_complete(this->get_node_base_interface(), fut_start) == rclcpp::FutureReturnCode::SUCCESS) {
    RCLCPP_INFO(this->get_logger(), "    Result: %s", fut_start.get()->message.c_str());
  } else {
    RCLCPP_ERROR(this->get_logger(), "    START service call failed.");
    return;
  }

  // Step 3: PAUSE
  RCLCPP_INFO(this->get_logger(), "--> Step 3: Sending PAUSE...");
  auto req_pause = std::make_shared<example_interfaces::srv::Trigger::Request>();
  auto fut_pause = cli_pause_->async_send_request(req_pause);
  if (rclcpp::spin_until_future_complete(this->get_node_base_interface(), fut_pause) == rclcpp::FutureReturnCode::SUCCESS) {
    RCLCPP_INFO(this->get_logger(), "    Result: %s", fut_pause.get()->message.c_str());
  } else {
    RCLCPP_ERROR(this->get_logger(), "    PAUSE service call failed.");
    return;
  }

  // Step 4: RESUME
  RCLCPP_INFO(this->get_logger(), "--> Step 4: Sending RESUME...");
  auto req_resume = std::make_shared<example_interfaces::srv::Trigger::Request>();
  auto fut_resume = cli_resume_->async_send_request(req_resume);
  if (rclcpp::spin_until_future_complete(this->get_node_base_interface(), fut_resume) == rclcpp::FutureReturnCode::SUCCESS) {
    RCLCPP_INFO(this->get_logger(), "    Result: %s", fut_resume.get()->message.c_str());
  } else {
    RCLCPP_ERROR(this->get_logger(), "    RESUME service call failed.");
    return;
  }

  // Step 5: STOP
  RCLCPP_INFO(this->get_logger(), "--> Step 5: Sending STOP (False)...");
  auto req_stop = std::make_shared<example_interfaces::srv::SetBool::Request>();
  req_stop->data = false;
  auto fut_stop = cli_set_mode_->async_send_request(req_stop);
  if (rclcpp::spin_until_future_complete(this->get_node_base_interface(), fut_stop) == rclcpp::FutureReturnCode::SUCCESS) {
    RCLCPP_INFO(this->get_logger(), "    Result: %s", fut_stop.get()->message.c_str());
  } else {
    RCLCPP_ERROR(this->get_logger(), "    STOP service call failed.");
    return;
  }

  // Step 6: Test Invalid Direct START from STOPPED
  RCLCPP_INFO(this->get_logger(), "--> Step 6: Testing defensive error handling (START from STOPPED)...");
  auto req_invalid = std::make_shared<example_interfaces::srv::SetBool::Request>();
  req_invalid->data = true;
  auto fut_invalid = cli_set_mode_->async_send_request(req_invalid);
  if (rclcpp::spin_until_future_complete(this->get_node_base_interface(), fut_invalid) == rclcpp::FutureReturnCode::SUCCESS) {
    auto res = fut_invalid.get();
    if (!res->success) {
      RCLCPP_INFO(this->get_logger(), "    [PASSED] Server correctly rejected invalid transition: %s", res->message.c_str());
    } else {
      RCLCPP_ERROR(this->get_logger(), "    [FAILED] Server erroneously accepted invalid transition!");
    }
  } else {
    RCLCPP_ERROR(this->get_logger(), "    Invalid transition test service call failed.");
  }
}

}  // namespace ros2_learning_services

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<ros2_learning_services::SafeModeSequenceClient>();
  if (node->wait_for_all_services()) {
    node->run_sequence();
  } else {
    RCLCPP_ERROR(node->get_logger(), "Services not available after timeout.");
  }
  rclcpp::shutdown();
  return 0;
}
```

---

## 🚀 Execution Commands

> [!CAUTION]
> **Start Only One Mode Server in Terminal 1**
>
> Start **either** Option A (`robot_mode_service`) **or** Option B (`robot_mode_service_cpp`), not both at once. If you switch servers, press `Ctrl+C` first so there are no duplicate `/robot/*_mode` servers.

### Terminal 1 — Option A: Start Python Server
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_services robot_mode_service
```
*What this runs:* Starts the Python robot state machine server in `[IDLE]` so the automated test client in Terminal 2 has a server to talk to.

*Expected Output:*
```text
[INFO] [<timestamp>] [robot_mode_service]: RobotModeServer initialized. Current state: [IDLE]
[INFO] [<timestamp>] [robot_mode_service]: Services available: /robot/set_run_mode, /robot/pause_mode, /robot/resume_mode, /robot/reset_mode
[INFO] [<timestamp>] [robot_mode_service]: Robot state machine RESET to [IDLE].
[INFO] [<timestamp>] [robot_mode_service]: Transition successful. State is now [RUNNING].
[INFO] [<timestamp>] [robot_mode_service]: Robot mission PAUSED.
[INFO] [<timestamp>] [robot_mode_service]: Transition successful. State is now [RUNNING].
[INFO] [<timestamp>] [robot_mode_service]: Robot brought to immediate stop. State is now [STOPPED].
[ERROR] [<timestamp>] [robot_mode_service]: Cannot transition directly from [STOPPED] to [RUNNING]. Must RESET first.
```
*What the output means:* The first two lines appear at startup; the remaining lines appear as Terminal 2 steps through the test—ending with an `[ERROR]` when the client intentionally tests an unsafe jump from `STOPPED` to `RUNNING`.

### Terminal 1 — Option B: Start C++ Server
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_services robot_mode_service_cpp
```
*What this runs:* Starts the C++ robot state machine server in `[IDLE]`, exposing the exact same `/robot/*` services as Option A.

*Expected Output:*
```text
[INFO] [<timestamp>] [robot_mode_service_cpp]: RobotModeServer (C++) initialized. Current state: [IDLE]
[INFO] [<timestamp>] [robot_mode_service_cpp]: Robot state machine RESET to [IDLE].
[INFO] [<timestamp>] [robot_mode_service_cpp]: Transition successful. State is now [RUNNING].
[INFO] [<timestamp>] [robot_mode_service_cpp]: Robot mission PAUSED.
[INFO] [<timestamp>] [robot_mode_service_cpp]: Transition successful. State is now [RUNNING].
[INFO] [<timestamp>] [robot_mode_service_cpp]: Robot brought to immediate stop. State is now [STOPPED].
[ERROR] [<timestamp>] [robot_mode_service_cpp]: Cannot transition directly from [STOPPED] to [RUNNING]. Must RESET first.
```
*What the output means:* The C++ server tracks every state change (`IDLE` $\to$ `RUNNING` $\to$ `PAUSED` $\to$ `RUNNING` $\to$ `STOPPED`) and blocks the illegal `STOPPED` $\to$ `RUNNING` jump.

### Terminal 2 — Option A: Run Python Client Solution
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_services safe_mode_client_py
```
*What this runs:* Runs the automated Python test client, which checks all 4 services, walks through `RESET -> START -> PAUSE -> RESUME -> STOP`, verifies that a direct `START` from `STOPPED` is rejected, and exits.

*Expected Output:*
```text
[INFO] [<timestamp>] [safe_mode_sequence_client]: Starting automated state machine verification sequence...
[INFO] [<timestamp>] [safe_mode_sequence_client]: --> Step 1: Sending RESET...
[INFO] [<timestamp>] [safe_mode_sequence_client]:     Result: Robot state machine RESET to [IDLE].
[INFO] [<timestamp>] [safe_mode_sequence_client]: --> Step 2: Sending START (True)...
[INFO] [<timestamp>] [safe_mode_sequence_client]:     Result: Transition successful. State is now [RUNNING].
[INFO] [<timestamp>] [safe_mode_sequence_client]: --> Step 3: Sending PAUSE...
[INFO] [<timestamp>] [safe_mode_sequence_client]:     Result: Robot mission PAUSED.
[INFO] [<timestamp>] [safe_mode_sequence_client]: --> Step 4: Sending RESUME...
[INFO] [<timestamp>] [safe_mode_sequence_client]:     Result: Transition successful. State is now [RUNNING].
[INFO] [<timestamp>] [safe_mode_sequence_client]: --> Step 5: Sending STOP (False)...
[INFO] [<timestamp>] [safe_mode_sequence_client]:     Result: Robot brought to immediate stop. State is now [STOPPED].
[INFO] [<timestamp>] [safe_mode_sequence_client]: --> Step 6: Testing defensive error handling (START from STOPPED)...
[INFO] [<timestamp>] [safe_mode_sequence_client]:     [PASSED] Server correctly rejected invalid transition: Cannot transition directly from [STOPPED] to [RUNNING]. Must RESET first.
```
*What the output means:* Steps 1–5 confirm all normal transitions work, and `[PASSED]` in Step 6 proves the robot's safety rule works—refusing to start again until someone resets it first.

### Terminal 2 — Option B: Run C++ Client Solution
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_services safe_mode_client_cpp
```
*What this runs:* Runs the C++ version of the automated 6-step state machine test client and exits automatically when finished.

*Expected Output:*
```text
[INFO] [<timestamp>] [safe_mode_sequence_client]: Starting automated state machine verification sequence (C++)...
[INFO] [<timestamp>] [safe_mode_sequence_client]: --> Step 1: Sending RESET...
[INFO] [<timestamp>] [safe_mode_sequence_client]:     Result: Robot state machine RESET to [IDLE].
[INFO] [<timestamp>] [safe_mode_sequence_client]: --> Step 2: Sending START (True)...
[INFO] [<timestamp>] [safe_mode_sequence_client]:     Result: Transition successful. State is now [RUNNING].
[INFO] [<timestamp>] [safe_mode_sequence_client]: --> Step 3: Sending PAUSE...
[INFO] [<timestamp>] [safe_mode_sequence_client]:     Result: Robot mission PAUSED.
[INFO] [<timestamp>] [safe_mode_sequence_client]: --> Step 4: Sending RESUME...
[INFO] [<timestamp>] [safe_mode_sequence_client]:     Result: Transition successful. State is now [RUNNING].
[INFO] [<timestamp>] [safe_mode_sequence_client]: --> Step 5: Sending STOP (False)...
[INFO] [<timestamp>] [safe_mode_sequence_client]:     Result: Robot brought to immediate stop. State is now [STOPPED].
[INFO] [<timestamp>] [safe_mode_sequence_client]: --> Step 6: Testing defensive error handling (START from STOPPED)...
[INFO] [<timestamp>] [safe_mode_sequence_client]:     [PASSED] Server correctly rejected invalid transition: Cannot transition directly from [STOPPED] to [RUNNING]. Must RESET first.
```
*What the output means:* Just like the Python client, this C++ client confirms every legal state transition works and that Step 6's unsafe `START` from `STOPPED` is safely blocked (`[PASSED]`).

---

⬅️ **Back to:** [Lesson 03: Services & Clients](../README.md)
