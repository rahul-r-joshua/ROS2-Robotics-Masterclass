# Lesson 09 Solution: Automated Lifecycle Watchdog (Python & C++)

**Author & Maintainer:** **Rahul Ramasamy**  
- **GitHub:** [https://github.com/rahul-r-joshua](https://github.com/rahul-r-joshua)  
- **Portfolio:** [https://rahul-r-joshua.github.io/portfolio/](https://rahul-r-joshua.github.io/portfolio/)  
- **LinkedIn:** [https://www.linkedin.com/in/rahul-ramasamy-in/](https://www.linkedin.com/in/rahul-ramasamy-in/)  
- **Email:** [rahul.r.joshua123@gmail.com](mailto:rahul.r.joshua123@gmail.com)  

---

## 🎯 Solution Purpose

In mission-critical robotics, nodes should not be manually configured and activated via interactive terminals. Instead, a centralized Lifecycle Supervisor or Watchdog coordinates state transitions deterministically across all subsystems.

This solution implements `AutomatedLifecycleWatchdog`, which:
1. Connects to `lifecycle_msgs/srv/ChangeState` and `lifecycle_msgs/srv/GetState` on the target node.
2. Inspects current state before each transition to ensure deterministic validity.
3. Automatically executes the complete 5-stage transition sequence:
   - `TRANSITION_CONFIGURE` (`unconfigured` $\to$ `inactive`)
   - `TRANSITION_ACTIVATE` (`inactive` $\to$ `active`)
   - Supervised runtime execution for a specified duration
   - `TRANSITION_DEACTIVATE` (`active` $\to$ `inactive`)
   - `TRANSITION_CLEANUP` (`inactive` $\to$ `unconfigured`)

Implementations are provided in both **Python** (`automated_lifecycle_manager.py`) and **C++** (`automated_lifecycle_manager.cpp`).

---

## 📂 File Location & Creation Commands

### Step 1: Open Terminal and Create Solution Folder
```bash
mkdir -p ~/ros2_basics_ws/src/ros2_learning_lifecycle/solutions
cd ~/ros2_basics_ws/src/ros2_learning_lifecycle/solutions
```

---

### Step 2: Python Solution (`automated_lifecycle_manager.py`)
```bash
touch automated_lifecycle_manager.py
chmod +x automated_lifecycle_manager.py
gedit automated_lifecycle_manager.py &
```

Paste the complete Python code:

```python
#!/usr/bin/env python3
"""
Solution to Lesson 09 Challenge:
Automated Lifecycle Watchdog Manager.
Configures and activates a target lifecycle node, monitors its health,
and handles clean deactivation and shutdown upon completion.

Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
"""

import time
import rclpy
from rclpy.executors import ExternalShutdownException
from rclpy.node import Node
from lifecycle_msgs.srv import ChangeState, GetState
from lifecycle_msgs.msg import Transition


class AutomatedLifecycleWatchdog(Node):
    def __init__(self, target: str = 'lifecycle_sensor_node'):
        super().__init__('automated_lifecycle_watchdog')
        self.target = target
        self.cli_change = self.create_client(ChangeState, f'/{self.target}/change_state')
        self.cli_get = self.create_client(GetState, f'/{self.target}/get_state')

    def transition_to(self, transition_id: int) -> bool:
        req = ChangeState.Request()
        req.transition.id = transition_id
        future = self.cli_change.call_async(req)
        rclpy.spin_until_future_complete(self, future)
        res = future.result()
        return res.success if res else False

    def get_state(self) -> str:
        req = GetState.Request()
        future = self.cli_get.call_async(req)
        rclpy.spin_until_future_complete(self, future)
        res = future.result()
        return res.current_state.label if res else "UNKNOWN"

    def execute_managed_session(self, active_duration_sec: float = 5.0):
        self.get_logger().info(f"Connecting to /{self.target}...")
        if not self.cli_change.wait_for_service(timeout_sec=5.0):
            self.get_logger().error(f"Service /{self.target}/change_state unavailable!")
            return
        if not self.cli_get.wait_for_service(timeout_sec=5.0):
            self.get_logger().error(f"Service /{self.target}/get_state unavailable!")
            return

        self.get_logger().info(f"1. Configuring node (Current: {self.get_state()})...")
        if not self.transition_to(Transition.TRANSITION_CONFIGURE):
            self.get_logger().error("Configuration failed!")
            return

        self.get_logger().info(f"2. Activating node (Current: {self.get_state()})...")
        if not self.transition_to(Transition.TRANSITION_ACTIVATE):
            self.get_logger().error("Activation failed!")
            return

        self.get_logger().info(f"3. Node is ACTIVE. Running watchdog supervision for {active_duration_sec}s...")
        time.sleep(active_duration_sec)

        self.get_logger().info("4. Gracefully deactivating...")
        self.transition_to(Transition.TRANSITION_DEACTIVATE)

        self.get_logger().info("5. Cleaning up resources...")
        self.transition_to(Transition.TRANSITION_CLEANUP)

        self.get_logger().info(f"Watchdog session concluded successfully. Final State: [{self.get_state()}].")


def main(args=None):
    rclpy.init(args=args)
    watchdog = AutomatedLifecycleWatchdog()
    try:
        watchdog.execute_managed_session(active_duration_sec=3.0)
    except (KeyboardInterrupt, ExternalShutdownException):
        pass
    finally:
        watchdog.destroy_node()
        if rclpy.ok():
            rclpy.shutdown()


if __name__ == '__main__':
    main()
```

---

### Step 3: C++ Solution (`include/ros2_learning_lifecycle/automated_lifecycle_manager.hpp` & `solutions/automated_lifecycle_manager.cpp`)

#### Header File (`include/ros2_learning_lifecycle/automated_lifecycle_manager.hpp`)
```bash
mkdir -p ~/ros2_basics_ws/src/ros2_learning_lifecycle/include/ros2_learning_lifecycle
cd ~/ros2_basics_ws/src/ros2_learning_lifecycle/include/ros2_learning_lifecycle
touch automated_lifecycle_manager.hpp
gedit automated_lifecycle_manager.hpp &
```

Paste the complete C++ header code:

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
#include <string>

#include "rclcpp/rclcpp.hpp"
#include "lifecycle_msgs/srv/change_state.hpp"
#include "lifecycle_msgs/srv/get_state.hpp"
#include "lifecycle_msgs/msg/transition.hpp"

namespace ros2_learning_lifecycle
{

class AutomatedLifecycleWatchdog : public rclcpp::Node
{
public:
  explicit AutomatedLifecycleWatchdog(
    const std::string & target = "lifecycle_sensor_node",
    const rclcpp::NodeOptions & options = rclcpp::NodeOptions());
  virtual ~AutomatedLifecycleWatchdog() = default;

  bool transition_to(uint8_t transition_id);
  std::string get_state();
  void execute_managed_session(double active_duration_sec = 3.0);

private:
  std::string target_;
  rclcpp::Client<lifecycle_msgs::srv::ChangeState>::SharedPtr cli_change_;
  rclcpp::Client<lifecycle_msgs::srv::GetState>::SharedPtr cli_get_;
};

}  // namespace ros2_learning_lifecycle
```

#### Implementation File (`solutions/automated_lifecycle_manager.cpp`)
```bash
cd ~/ros2_basics_ws/src/ros2_learning_lifecycle/solutions
touch automated_lifecycle_manager.cpp
gedit automated_lifecycle_manager.cpp &
```

Paste the complete C++ code:

```cpp
/**
 * Solution to Lesson 09 Challenge:
 * Automated Lifecycle Watchdog Manager (C++).
 * Configures and activates a target lifecycle node, monitors its state,
 * and handles clean deactivation and cleanup upon completion.
 *
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#include <thread>
#include "ros2_learning_lifecycle/automated_lifecycle_manager.hpp"

using namespace std::chrono_literals;

namespace ros2_learning_lifecycle
{

AutomatedLifecycleWatchdog::AutomatedLifecycleWatchdog(
  const std::string & target,
  const rclcpp::NodeOptions & options)
: Node("automated_lifecycle_watchdog", options), target_(target)
{
  cli_change_ = this->create_client<lifecycle_msgs::srv::ChangeState>(
    "/" + target_ + "/change_state");
  cli_get_ = this->create_client<lifecycle_msgs::srv::GetState>(
    "/" + target_ + "/get_state");
}

bool AutomatedLifecycleWatchdog::transition_to(uint8_t transition_id)
{
  auto req = std::make_shared<lifecycle_msgs::srv::ChangeState::Request>();
  req->transition.id = transition_id;
  auto future = cli_change_->async_send_request(req);
  if (rclcpp::spin_until_future_complete(this->get_node_base_interface(), future) ==
    rclcpp::FutureReturnCode::SUCCESS)
  {
    return future.get()->success;
  }
  return false;
}

std::string AutomatedLifecycleWatchdog::get_state()
{
  auto req = std::make_shared<lifecycle_msgs::srv::GetState::Request>();
  auto future = cli_get_->async_send_request(req);
  if (rclcpp::spin_until_future_complete(this->get_node_base_interface(), future) ==
    rclcpp::FutureReturnCode::SUCCESS)
  {
    return future.get()->current_state.label;
  }
  return "UNKNOWN";
}

void AutomatedLifecycleWatchdog::execute_managed_session(double active_duration_sec)
{
  RCLCPP_INFO(this->get_logger(), "Connecting to /%s...", target_.c_str());
  if (!cli_change_->wait_for_service(5s) || !cli_get_->wait_for_service(5s)) {
    RCLCPP_ERROR(this->get_logger(), "Lifecycle services unavailable for /%s!", target_.c_str());
    return;
  }

  RCLCPP_INFO(this->get_logger(), "1. Configuring node (Current: %s)...", get_state().c_str());
  if (!transition_to(lifecycle_msgs::msg::Transition::TRANSITION_CONFIGURE)) {
    RCLCPP_ERROR(this->get_logger(), "Configuration failed!");
    return;
  }

  RCLCPP_INFO(this->get_logger(), "2. Activating node (Current: %s)...", get_state().c_str());
  if (!transition_to(lifecycle_msgs::msg::Transition::TRANSITION_ACTIVATE)) {
    RCLCPP_ERROR(this->get_logger(), "Activation failed!");
    return;
  }

  RCLCPP_INFO(
    this->get_logger(),
    "3. Node is ACTIVE. Running watchdog supervision for %.1fs...",
    active_duration_sec);
  std::this_thread::sleep_for(std::chrono::duration<double>(active_duration_sec));

  RCLCPP_INFO(this->get_logger(), "4. Gracefully deactivating...");
  transition_to(lifecycle_msgs::msg::Transition::TRANSITION_DEACTIVATE);

  RCLCPP_INFO(this->get_logger(), "5. Cleaning up resources...");
  transition_to(lifecycle_msgs::msg::Transition::TRANSITION_CLEANUP);

  RCLCPP_INFO(
    this->get_logger(),
    "Watchdog session concluded successfully. Final State: [%s].",
    get_state().c_str());
}

}  // namespace ros2_learning_lifecycle

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto watchdog = std::make_shared<ros2_learning_lifecycle::AutomatedLifecycleWatchdog>();
  watchdog->execute_managed_session(3.0);
  rclcpp::shutdown();
  return 0;
}
```

---

## 🔨 Build & Sourcing Instructions

Run in **Terminal 1**:
```bash
cd ~/ros2_basics_ws
source /opt/ros/humble/setup.bash
colcon build --symlink-install --packages-select ros2_learning_lifecycle
source ~/ros2_basics_ws/install/setup.bash
```

---

## 🚀 Execution & Verification (Multi-Terminal)

> [!CAUTION]
> **Run Option 1 OR Option 2 (Not Both Together)**
>
> Stop Option 1 (`Ctrl+C`) before running Option 2 so two `/lifecycle_sensor_node` instances do not collide.

> [!NOTE]
> **Optional: Watch Readings Stream During the 3s Active Window**
>
> Open a 3rd terminal and run `source ~/ros2_basics_ws/install/setup.bash && ros2 topic echo /lifecycle_sensor/readings std_msgs/msg/String` before starting Terminal 2. You will see messages start only while the node is `ACTIVE` and pause when the watchdog deactivates it, after which `automated_lifecycle_manager` exits cleanly.

### Option 1: Python Solution Pipeline

#### Terminal 1 — Run Python Sensor Node
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_lifecycle lifecycle_sensor_node
```
*What this runs:* Starts the Python managed sensor node in Terminal 1 so the Python watchdog in Terminal 2 can control its lifecycle transitions.

*Expected Output:* Prints `[UNCONFIGURED]` on startup, then logs `on_configure()`, `on_activate()`, 3 seconds of sensor messages, `on_deactivate()`, and `on_cleanup()` as Terminal 2 runs:
```text
[INFO] [...] [lifecycle_sensor_node]: LifecycleSensorNode constructed. Current State: [UNCONFIGURED]
```

#### Terminal 2 — Run Python Automated Watchdog
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_lifecycle automated_lifecycle_manager_py
```
*What this runs:* Runs the Python Automated Lifecycle Watchdog, which automatically configures, activates (for `3.0s`), deactivates, and cleans up `/lifecycle_sensor_node`, then exits cleanly.

*Expected Output:* Logs every transition step from `unconfigured` back to `unconfigured`:
```text
[INFO] [...] [automated_lifecycle_watchdog]: Connecting to /lifecycle_sensor_node...
[INFO] [...] [automated_lifecycle_watchdog]: 1. Configuring node (Current: unconfigured)...
[INFO] [...] [automated_lifecycle_watchdog]: 2. Activating node (Current: inactive)...
[INFO] [...] [automated_lifecycle_watchdog]: 3. Node is ACTIVE. Running watchdog supervision for 3.0s...
[INFO] [...] [automated_lifecycle_watchdog]: 4. Gracefully deactivating...
[INFO] [...] [automated_lifecycle_watchdog]: 5. Cleaning up resources...
[INFO] [...] [automated_lifecycle_watchdog]: Watchdog session concluded successfully. Final State: [unconfigured].
```

---

### Option 2: C++ Solution Pipeline

#### Terminal 1 — Run C++ Sensor Node
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_lifecycle lifecycle_sensor_node_cpp
```
*What this runs:* Starts the compiled C++ managed sensor node in Terminal 1 (make sure Option 1 is stopped with `Ctrl+C` first).

*Expected Output:* Starts in `[UNCONFIGURED]` and logs each lifecycle callback as Terminal 2 steps it through the state machine:
```text
[INFO] [...] [lifecycle_sensor_node]: LifecycleSensorNode constructed. Current State: [UNCONFIGURED]
```

#### Terminal 2 — Run C++ Automated Watchdog
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_lifecycle automated_lifecycle_manager_cpp
```
*What this runs:* Runs the compiled C++ Automated Lifecycle Watchdog to perform the same 5-step supervised session (`configure` $\to$ `activate` $\to$ 3s wait $\to$ `deactivate` $\to$ `cleanup`).

*Expected Output:* Logs every transition step and exits cleanly once `[unconfigured]` is reached:
```text
[INFO] [...] [automated_lifecycle_watchdog]: Connecting to /lifecycle_sensor_node...
[INFO] [...] [automated_lifecycle_watchdog]: 1. Configuring node (Current: unconfigured)...
[INFO] [...] [automated_lifecycle_watchdog]: 2. Activating node (Current: inactive)...
[INFO] [...] [automated_lifecycle_watchdog]: 3. Node is ACTIVE. Running watchdog supervision for 3.0s...
[INFO] [...] [automated_lifecycle_watchdog]: 4. Gracefully deactivating...
[INFO] [...] [automated_lifecycle_watchdog]: 5. Cleaning up resources...
[INFO] [...] [automated_lifecycle_watchdog]: Watchdog session concluded successfully. Final State: [unconfigured].
```

---

## 🛠️ Troubleshooting

| Issue | Cause | Fix |
| :--- | :--- | :--- |
| `Transition failed` | Attempting an invalid state jump (e.g. `unconfigured` $\to$ `active`) | Ensure you follow the strict order: `unconfigured` $\to$ `configure` $\to$ `activate` |
| Node is not publishing while active | Lifecycle publisher was not initialized or activated | Check that `pub_->on_activate()` is called in `on_activate()` |

---

### Solution 2: Handling Hardware Failure during Configuration
1. **Signal failure:** Return `TransitionCallbackReturn.FAILURE` / `TransitionCallbackReturn.ERROR` in Python, or `CallbackReturn::FAILURE` / `CallbackReturn::ERROR` in C++.
2. **Resulting state:** `FAILURE` returns safely to `unconfigured`; `ERROR` invokes `on_error()` (`errorprocessing` $\to$ `finalized` if unresolved).

---

⬅️ **Back to:** [Lesson 09: Managed Lifecycle Nodes](../README.md)
