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

```python
#!/usr/bin/env python3
"""
Solution to Lesson 03 Challenge:
Automated Safe Mode Client that validates state transitions and handles invalid commands.

Author: Rahul Ramasamy
"""

import time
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

    def run_sequence(self):
        self.get_logger().info("Starting automated state machine verification sequence (Python)...")

        # Step 1: RESET
        self.get_logger().info("--> Step 1: Sending RESET...")
        res = self.call_trigger(self.cli_reset)
        self.get_logger().info(f"    Result: {res.message}")

        # Step 2: START
        self.get_logger().info("--> Step 2: Sending START (True)...")
        res = self.call_set_mode(True)
        self.get_logger().info(f"    Result: {res.message}")

        # Step 3: PAUSE
        self.get_logger().info("--> Step 3: Sending PAUSE...")
        res = self.call_trigger(self.cli_pause)
        self.get_logger().info(f"    Result: {res.message}")

        # Step 4: RESUME
        self.get_logger().info("--> Step 4: Sending RESUME...")
        res = self.call_trigger(self.cli_resume)
        self.get_logger().info(f"    Result: {res.message}")

        # Step 5: STOP
        self.get_logger().info("--> Step 5: Sending STOP (False)...")
        res = self.call_set_mode(False)
        self.get_logger().info(f"    Result: {res.message}")

        # Step 6: Test Invalid Direct START from STOPPED
        self.get_logger().info("--> Step 6: Testing defensive error handling (START from STOPPED)...")
        res = self.call_set_mode(True)
        if not res.success:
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

### 2. C++ Solution (`solutions/safe_mode_client.cpp`)

```cpp
/**
 * @file safe_mode_client.cpp
 * @brief Solution to Lesson 03 Challenge in C++: Automated Safe Mode Client
 * @author Rahul Ramasamy
 */

#include <chrono>
#include <memory>
#include <string>
#include "rclcpp/rclcpp.hpp"
#include "example_interfaces/srv/set_bool.hpp"
#include "example_interfaces/srv/trigger.hpp"

using namespace std::chrono_literals;

class SafeModeSequenceClient : public rclcpp::Node
{
public:
  SafeModeSequenceClient()
  : Node("safe_mode_sequence_client")
  {
    cli_set_mode_ = this->create_client<example_interfaces::srv::SetBool>("/robot/set_run_mode");
    cli_pause_ = this->create_client<example_interfaces::srv::Trigger>("/robot/pause_mode");
    cli_resume_ = this->create_client<example_interfaces::srv::Trigger>("/robot/resume_mode");
    cli_reset_ = this->create_client<example_interfaces::srv::Trigger>("/robot/reset_mode");
  }

  bool wait_for_all_services(std::chrono::seconds timeout = 3s)
  {
    if (!cli_set_mode_->wait_for_service(timeout)) return false;
    if (!cli_pause_->wait_for_service(timeout)) return false;
    if (!cli_resume_->wait_for_service(timeout)) return false;
    if (!cli_reset_->wait_for_service(timeout)) return false;
    return true;
  }

  void run_sequence()
  {
    RCLCPP_INFO(this->get_logger(), "Starting automated state machine verification sequence (C++)...");

    // Step 1: RESET
    RCLCPP_INFO(this->get_logger(), "--> Step 1: Sending RESET...");
    auto req_reset = std::make_shared<example_interfaces::srv::Trigger::Request>();
    auto fut_reset = cli_reset_->async_send_request(req_reset);
    if (rclcpp::spin_until_future_complete(this->get_node_base_interface(), fut_reset) == rclcpp::FutureReturnCode::SUCCESS) {
      RCLCPP_INFO(this->get_logger(), "    Result: %s", fut_reset.get()->message.c_str());
    }

    // Step 2: START
    RCLCPP_INFO(this->get_logger(), "--> Step 2: Sending START (True)...");
    auto req_start = std::make_shared<example_interfaces::srv::SetBool::Request>();
    req_start->data = true;
    auto fut_start = cli_set_mode_->async_send_request(req_start);
    if (rclcpp::spin_until_future_complete(this->get_node_base_interface(), fut_start) == rclcpp::FutureReturnCode::SUCCESS) {
      RCLCPP_INFO(this->get_logger(), "    Result: %s", fut_start.get()->message.c_str());
    }

    // Step 3: PAUSE
    RCLCPP_INFO(this->get_logger(), "--> Step 3: Sending PAUSE...");
    auto req_pause = std::make_shared<example_interfaces::srv::Trigger::Request>();
    auto fut_pause = cli_pause_->async_send_request(req_pause);
    if (rclcpp::spin_until_future_complete(this->get_node_base_interface(), fut_pause) == rclcpp::FutureReturnCode::SUCCESS) {
      RCLCPP_INFO(this->get_logger(), "    Result: %s", fut_pause.get()->message.c_str());
    }

    // Step 4: RESUME
    RCLCPP_INFO(this->get_logger(), "--> Step 4: Sending RESUME...");
    auto req_resume = std::make_shared<example_interfaces::srv::Trigger::Request>();
    auto fut_resume = cli_resume_->async_send_request(req_resume);
    if (rclcpp::spin_until_future_complete(this->get_node_base_interface(), fut_resume) == rclcpp::FutureReturnCode::SUCCESS) {
      RCLCPP_INFO(this->get_logger(), "    Result: %s", fut_resume.get()->message.c_str());
    }

    // Step 5: STOP
    RCLCPP_INFO(this->get_logger(), "--> Step 5: Sending STOP (False)...");
    auto req_stop = std::make_shared<example_interfaces::srv::SetBool::Request>();
    req_stop->data = false;
    auto fut_stop = cli_set_mode_->async_send_request(req_stop);
    if (rclcpp::spin_until_future_complete(this->get_node_base_interface(), fut_stop) == rclcpp::FutureReturnCode::SUCCESS) {
      RCLCPP_INFO(this->get_logger(), "    Result: %s", fut_stop.get()->message.c_str());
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
    }
  }

private:
  rclcpp::Client<example_interfaces::srv::SetBool>::SharedPtr cli_set_mode_;
  rclcpp::Client<example_interfaces::srv::Trigger>::SharedPtr cli_pause_;
  rclcpp::Client<example_interfaces::srv::Trigger>::SharedPtr cli_resume_;
  rclcpp::Client<example_interfaces::srv::Trigger>::SharedPtr cli_reset_;
};

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<SafeModeSequenceClient>();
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

### Terminal 1 — Option A: Start Python Server
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_services robot_mode_service
```

### Terminal 1 — Option B: Start C++ Server
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_services robot_mode_service_cpp
```

### Terminal 2 — Option A: Run Python Client Solution
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_services safe_mode_client_py
```

### Terminal 2 — Option B: Run C++ Client Solution
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_services safe_mode_client_cpp
```

---

⬅️ **Back to:** [Lesson 03: Services & Clients](../README.md)
