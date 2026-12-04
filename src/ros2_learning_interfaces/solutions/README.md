# Lesson 08 Solution: Automated Battery Guard Node (Python & C++)

**Author & Maintainer:** **Rahul Ramasamy**  
- **GitHub:** [https://github.com/rahul-r-joshua](https://github.com/rahul-r-joshua)  
- **Portfolio:** [https://rahul-r-joshua.github.io/portfolio/](https://rahul-r-joshua.github.io/portfolio/)  
- **LinkedIn:** [https://www.linkedin.com/in/rahul-ramasamy-in/](https://www.linkedin.com/in/rahul-ramasamy-in/)  
- **Email:** [rahul.r.joshua123@gmail.com](mailto:rahul.r.joshua123@gmail.com)  

---

## 🎯 Solution Purpose

This challenge solution demonstrates building an autonomous watchdog node (`battery_guard_node`) that consumes custom ROS 2 messages and services defined in `ros2_learning_interfaces`:
1. Subscribes to `/robot/status` (`RobotStatus.msg`).
2. Monitors the `battery_percentage` field.
3. Automatically triggers an asynchronous service call to `/robot/set_custom_mode` (`SetRobotMode.srv`) when battery level falls below a safety threshold (default 15.0%).
4. Uses a one-shot latch (`charge_requested`) to avoid spamming the service on subsequent telemetry ticks.

Implementations are provided in both **Python** (`battery_guard_node.py`) and **C++** (`battery_guard_node.cpp`).

---

## 📂 File Location & Creation Commands

### Step 1: Open Terminal and Create Solution Folder
```bash
mkdir -p ~/ros2_basics_ws/src/ros2_learning_interfaces/solutions
cd ~/ros2_basics_ws/src/ros2_learning_interfaces/solutions
```

---

### Step 2: Python Solution (`battery_guard_node.py`)
```bash
touch battery_guard_node.py
chmod +x battery_guard_node.py
gedit battery_guard_node.py &
```

Paste the complete Python code:

```python
#!/usr/bin/env python3
"""
Solution to Lesson 08 Challenge:
Battery Guard Node.
Subscribes to '/robot/status', and automatically invokes '/robot/set_custom_mode'
to switch to 'CHARGING' when battery drops below 15.0%.

Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
"""

import rclpy
from rclpy.executors import ExternalShutdownException
from rclpy.node import Node
from ros2_learning_interfaces.msg import RobotStatus
from ros2_learning_interfaces.srv import SetRobotMode


class BatteryGuardNode(Node):
    def __init__(self, low_battery_threshold: float = 15.0):
        super().__init__('battery_guard_node')
        self.threshold = low_battery_threshold
        self.charge_requested = False

        self.sub = self.create_subscription(RobotStatus, '/robot/status', self._status_cb, 10)
        self.cli = self.create_client(SetRobotMode, '/robot/set_custom_mode')

        self.get_logger().info(f"BatteryGuardNode active. Monitoring threshold: {self.threshold}%")

    def _status_cb(self, msg: RobotStatus):
        if msg.battery_percentage <= self.threshold and not self.charge_requested:
            self.get_logger().warn(
                f"Battery level critically low ({msg.battery_percentage:.1f}%)! Requesting CHARGING mode..."
            )
            self._request_charge_mode()

    def _request_charge_mode(self):
        if not self.cli.service_is_ready():
            self.get_logger().error("Mode service not available to trigger charging!")
            return

        req = SetRobotMode.Request()
        req.mode = 'CHARGING'
        self.charge_requested = True
        future = self.cli.call_async(req)
        future.add_done_callback(self._charge_response_cb)

    def _charge_response_cb(self, future):
        try:
            res = future.result()
        except Exception as exc:
            self.charge_requested = False
            self.get_logger().error(f"Service call failed: {exc}")
            return
        if res and res.success:
            self.get_logger().info(f"Mode change confirmed: {res.message}")
        else:
            self.charge_requested = False
            self.get_logger().error("Failed to transition robot into CHARGING mode!")


def main(args=None):
    rclpy.init(args=args)
    node = BatteryGuardNode()
    try:
        rclpy.spin(node)
    except (KeyboardInterrupt, ExternalShutdownException):
        pass
    finally:
        node.destroy_node()
        if rclpy.ok():
            rclpy.shutdown()


if __name__ == '__main__':
    main()
```

---

### Step 3: C++ Solution (`include/ros2_learning_interfaces/battery_guard_node.hpp` & `solutions/battery_guard_node.cpp`)

#### Header File (`include/ros2_learning_interfaces/battery_guard_node.hpp`)
```bash
mkdir -p ~/ros2_basics_ws/src/ros2_learning_interfaces/include/ros2_learning_interfaces
cd ~/ros2_basics_ws/src/ros2_learning_interfaces/include/ros2_learning_interfaces
touch battery_guard_node.hpp
gedit battery_guard_node.hpp &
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
#include "rclcpp/rclcpp.hpp"
#include "ros2_learning_interfaces/msg/robot_status.hpp"
#include "ros2_learning_interfaces/srv/set_robot_mode.hpp"

namespace ros2_learning_interfaces
{

class BatteryGuardNode : public rclcpp::Node
{
public:
  explicit BatteryGuardNode(
    double threshold = 15.0,
    const rclcpp::NodeOptions & options = rclcpp::NodeOptions());
  virtual ~BatteryGuardNode() = default;

private:
  void status_callback(const ros2_learning_interfaces::msg::RobotStatus::SharedPtr msg);
  void request_charge_mode();

  double threshold_;
  bool charge_requested_;
  rclcpp::Subscription<ros2_learning_interfaces::msg::RobotStatus>::SharedPtr sub_;
  rclcpp::Client<ros2_learning_interfaces::srv::SetRobotMode>::SharedPtr client_;
};

}  // namespace ros2_learning_interfaces
```

#### Implementation File (`solutions/battery_guard_node.cpp`)
```bash
cd ~/ros2_basics_ws/src/ros2_learning_interfaces/solutions
touch battery_guard_node.cpp
gedit battery_guard_node.cpp &
```

Paste the complete C++ code:

```cpp
/**
 * Solution to Lesson 08 Challenge:
 * Battery Guard Node (C++).
 * Subscribes to '/robot/status', and automatically invokes '/robot/set_custom_mode'
 * to switch to 'CHARGING' when battery drops below 15.0%.
 *
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#include "ros2_learning_interfaces/battery_guard_node.hpp"

namespace ros2_learning_interfaces
{

BatteryGuardNode::BatteryGuardNode(double threshold, const rclcpp::NodeOptions & options)
: Node("battery_guard_node", options), threshold_(threshold), charge_requested_(false)
{
  sub_ = this->create_subscription<ros2_learning_interfaces::msg::RobotStatus>(
    "/robot/status", 10,
    std::bind(&BatteryGuardNode::status_callback, this, std::placeholders::_1));

  client_ = this->create_client<ros2_learning_interfaces::srv::SetRobotMode>(
    "/robot/set_custom_mode");

  RCLCPP_INFO(this->get_logger(), "BatteryGuardNode active (C++). Monitoring threshold: %.1f%%", threshold_);
}

void BatteryGuardNode::status_callback(const ros2_learning_interfaces::msg::RobotStatus::SharedPtr msg)
{
  if (msg->battery_percentage <= threshold_ && !charge_requested_) {
    RCLCPP_WARN(
      this->get_logger(),
      "Battery level critically low (%.1f%%)! Requesting CHARGING mode...",
      msg->battery_percentage);
    request_charge_mode();
  }
}

void BatteryGuardNode::request_charge_mode()
{
  if (!client_->service_is_ready()) {
    RCLCPP_ERROR(this->get_logger(), "Mode service not available to trigger charging!");
    return;
  }

  auto request = std::make_shared<ros2_learning_interfaces::srv::SetRobotMode::Request>();
  request->mode = "CHARGING";
  charge_requested_ = true;

  client_->async_send_request(
    request,
    [this](rclcpp::Client<ros2_learning_interfaces::srv::SetRobotMode>::SharedFuture future) {
      auto response = future.get();
      if (response && response->success) {
        RCLCPP_INFO(this->get_logger(), "Mode change confirmed: %s", response->message.c_str());
      } else {
        charge_requested_ = false;
        RCLCPP_ERROR(this->get_logger(), "Failed to transition robot into CHARGING mode!");
      }
    });
}

}  // namespace ros2_learning_interfaces

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<ros2_learning_interfaces::BatteryGuardNode>();
  rclcpp::spin(node);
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
colcon build --symlink-install --packages-select ros2_learning_interfaces
source ~/ros2_basics_ws/install/setup.bash
```

---

## 🚀 Execution & Verification (Multi-Terminal)

### Terminal 1 — Option A: Run Python Solution via `ros2 run`
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_interfaces battery_guard_node
```
*What this runs:* Starts the Python Battery Guard watchdog node in Terminal 1. It waits and watches `/robot/status` for any battery reading at or below `15.0%`.

*Expected Output:* Prints the startup banner immediately, then logs a `[WARN]` and `[ERROR]` once you send the low-battery message from Terminal 2:
```text
[INFO] [...] [battery_guard_node]: BatteryGuardNode active. Monitoring threshold: 15.0%
```

### Terminal 1 — Option B: Run Python Solution via Direct Script Execution
```bash
source ~/ros2_basics_ws/install/setup.bash
python3 ~/ros2_basics_ws/src/ros2_learning_interfaces/solutions/battery_guard_node.py
```

### Terminal 1 — Option C: Run Python Solution via `_py` Alias
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_interfaces battery_guard_node_py
```
*What this runs:* Runs the exact same Python Battery Guard node using its explicit `_py` executable name (use only one Option A/B/C/D at a time in Terminal 1).

*Expected Output:* Prints the same Python startup message and waits for `/robot/status`:
```text
[INFO] [...] [battery_guard_node]: BatteryGuardNode active. Monitoring threshold: 15.0%
```

### Terminal 1 — Option D: Run C++ Solution Node
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_interfaces battery_guard_node_cpp
```
*What this runs:* Starts the compiled C++ version of the Battery Guard watchdog node in Terminal 1 (use instead of Option A/B/C).

*Expected Output:* Prints the C++ startup confirmation and waits for `/robot/status` messages:
```text
[INFO] [...] [battery_guard_node]: BatteryGuardNode active (C++). Monitoring threshold: 15.0%
```

### Terminal 2: Publish Simulated Low-Battery Telemetry
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 topic pub --once -w 0 /robot/status ros2_learning_interfaces/msg/RobotStatus "{robot_name: 'SimpleBot', battery_percentage: 12.5, mode: 'IDLE', emergency_stop: false}"
```
*What this runs:* Sends a single pretend robot status update (`12.5%` battery, which is below `15.0%`) on `/robot/status` without waiting (`-w 0`) so we can test Terminal 1's low-battery alarm.

*Expected Output:* Terminal 2 prints the published message and exits, while Terminal 1 catches the `12.5%` reading and tries to request `CHARGING`:
```text
# Terminal 2:
publisher: beginning loop
publishing #1: ros2_learning_interfaces.msg.RobotStatus(robot_name='SimpleBot', battery_percentage=12.5, mode='IDLE', emergency_stop=False)

# Terminal 1:
[WARN] [...] [battery_guard_node]: Battery level critically low (12.5%)! Requesting CHARGING mode...
[ERROR] [...] [battery_guard_node]: Mode service not available to trigger charging!
```
> [!NOTE]
> **Why `[ERROR] Mode service not available` Is Normal Here**
>
> When testing `battery_guard_node` standalone in Lesson 08, no node is serving `/robot/set_custom_mode` yet (full mode-service integration happens in Lesson 10's Capstone). Seeing the `12.5%` `[WARN]` proves your node subscribed and deserialized the custom `RobotStatus` message properly.

---

## 🔍 Solution 2: Comprehensive CLI Interface Inspection

#### 1. List All Interfaces in the Package:
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 interface package ros2_learning_interfaces
```
*What this checks:* Lists every message, service, and action built inside `ros2_learning_interfaces` to confirm ROS 2 can find them all.

*Expected Output:* Prints all four custom interface paths:
```text
ros2_learning_interfaces/msg/RobotStatus
ros2_learning_interfaces/srv/SetRobotMode
ros2_learning_interfaces/action/MoveDistance
ros2_learning_interfaces/action/ExecuteTask
```

#### 2. Inspect Action Definition Structure:
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 interface show ros2_learning_interfaces/action/MoveDistance
```
*What this checks:* Displays the exact Goal, Result, and Feedback fields (separated by `---`) of the `MoveDistance` action.

*Expected Output:* Shows the verbatim `MoveDistance.action` definition:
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

#### 3. Publish One-Shot Test Message to `/robot/status` (Immediate - No Waiting):
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 topic pub --once -w 0 /robot/status ros2_learning_interfaces/msg/RobotStatus "{robot_name: 'SimpleBot', battery_percentage: 95.0, mode: 'RUNNING', emergency_stop: false}"
```
*What this runs:* Publishes one healthy-battery (`95.0%`) `RobotStatus` message right away (`--once -w 0`) and exits.

*Expected Output:* Confirms the single `RobotStatus` message was sent:
```text
publisher: beginning loop
publishing #1: ros2_learning_interfaces.msg.RobotStatus(robot_name='SimpleBot', battery_percentage=95.0, mode='RUNNING', emergency_stop=False)
```

#### 4. Publish Periodically at 1 Hz:
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 topic pub -r 1 /robot/status ros2_learning_interfaces/msg/RobotStatus "{robot_name: 'SimpleBot', battery_percentage: 95.0, mode: 'RUNNING', emergency_stop: false}"
```
*What this runs:* Continuously broadcasts the healthy `RobotStatus` message once every second (`-r 1` = 1 Hz) to mimic a live robot telemetry stream. Press `Ctrl+C` to stop.

*Expected Output:* Prints a new `publishing #N` line every second until you press `Ctrl+C`:
```text
publisher: beginning loop
publishing #1: ros2_learning_interfaces.msg.RobotStatus(robot_name='SimpleBot', battery_percentage=95.0, mode='RUNNING', emergency_stop=False)

publishing #2: ros2_learning_interfaces.msg.RobotStatus(robot_name='SimpleBot', battery_percentage=95.0, mode='RUNNING', emergency_stop=False)
```

---

## 🛠️ Troubleshooting

| Issue | Cause | Fix |
| :--- | :--- | :--- |
| `ModuleNotFoundError: ros2_learning_interfaces` | Package not compiled or overlay not sourced | Run `colcon build --packages-select ros2_learning_interfaces` and source `install/setup.bash` |
| Message field names don't match | Mismatch between `.msg` definition and python script | Verify field names with `ros2 interface show ros2_learning_interfaces/msg/RobotStatus` |

---

⬅️ **Back to:** [Lesson 08: Custom ROS 2 Interfaces](../README.md)
