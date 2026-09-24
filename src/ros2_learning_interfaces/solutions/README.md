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
Battery Guard Node (Python).
Subscribes to '/robot/status', and automatically invokes '/robot/set_custom_mode'
to switch to 'CHARGING' when battery drops below 15.0%.

Author: Rahul Ramasamy
"""

import rclpy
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

        self.get_logger().info(f"BatteryGuardNode active (Python). Monitoring threshold: {self.threshold}%")

    def _status_cb(self, msg: RobotStatus):
        if msg.battery_percentage <= self.threshold and not self.charge_requested:
            self.get_logger().warn(
                f"Battery level critically low ({msg.battery_percentage:.1f}%)! Requesting CHARGING mode..."
            )
            self._request_charge_mode()

    def _request_charge_mode(self):
        if not self.cli.wait_for_service(timeout_sec=2.0):
            self.get_logger().error("Mode service not available to trigger charging!")
            return

        req = SetRobotMode.Request()
        req.mode = 'CHARGING'
        self.charge_requested = True
        future = self.cli.call_async(req)
        future.add_done_callback(self._charge_response_cb)

    def _charge_response_cb(self, future):
        res = future.result()
        if res and res.success:
            self.get_logger().info(f"Mode change confirmed: {res.message}")
        else:
            self.get_logger().error("Failed to transition robot into CHARGING mode!")


def main(args=None):
    rclpy.init(args=args)
    node = BatteryGuardNode()
    try:
        rclpy.spin(node)
    except KeyboardInterrupt:
        pass
    finally:
        node.destroy_node()
        if rclpy.ok():
            rclpy.shutdown()


if __name__ == '__main__':
    main()
```

---

### Step 3: C++ Solution (`battery_guard_node.cpp`)
```bash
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
 */

#include <chrono>
#include <memory>
#include "rclcpp/rclcpp.hpp"
#include "ros2_learning_interfaces/msg/robot_status.hpp"
#include "ros2_learning_interfaces/srv/set_robot_mode.hpp"

class BatteryGuardNode : public rclcpp::Node
{
public:
  explicit BatteryGuardNode(double threshold = 15.0)
  : Node("battery_guard_node"), threshold_(threshold), charge_requested_(false)
  {
    sub_ = this->create_subscription<ros2_learning_interfaces::msg::RobotStatus>(
      "/robot/status", 10,
      std::bind(&BatteryGuardNode::status_callback, this, std::placeholders::_1));

    client_ = this->create_client<ros2_learning_interfaces::srv::SetRobotMode>(
      "/robot/set_custom_mode");

    RCLCPP_INFO(this->get_logger(), "BatteryGuardNode active (C++). Monitoring threshold: %.1f%%", threshold_);
  }

private:
  void status_callback(const ros2_learning_interfaces::msg::RobotStatus::SharedPtr msg)
  {
    if (msg->battery_percentage <= threshold_ && !charge_requested_) {
      RCLCPP_WARN(
        this->get_logger(),
        "Battery level critically low (%.1f%%)! Requesting CHARGING mode...",
        msg->battery_percentage);
      request_charge_mode();
    }
  }

  void request_charge_mode()
  {
    if (!client_->wait_for_service(std::chrono::seconds(2))) {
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
        if (response->success) {
          RCLCPP_INFO(this->get_logger(), "Mode change confirmed: %s", response->message.c_str());
        } else {
          RCLCPP_ERROR(this->get_logger(), "Failed to transition robot into CHARGING mode!");
        }
      });
  }

  double threshold_;
  bool charge_requested_;
  rclcpp::Subscription<ros2_learning_interfaces::msg::RobotStatus>::SharedPtr sub_;
  rclcpp::Client<ros2_learning_interfaces::srv::SetRobotMode>::SharedPtr client_;
};

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<BatteryGuardNode>();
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
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_interfaces battery_guard_node
```

### Terminal 1 — Option B: Run Python Solution via Direct Script Execution
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
python3 ~/ros2_basics_ws/src/ros2_learning_interfaces/solutions/battery_guard_node.py
```

### Terminal 1 — Option C: Run Python Solution via `_py` Alias
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_interfaces battery_guard_node_py
```

### Terminal 1 — Option D: Run C++ Solution Node
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_interfaces battery_guard_node_cpp
```

### Terminal 2: Publish Simulated Low-Battery Telemetry
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 topic pub --once -w 0 /robot/status ros2_learning_interfaces/msg/RobotStatus "{robot_name: 'SimpleBot', battery_percentage: 12.5, mode: 'IDLE', emergency_stop: false}"
```

### Expected Output in Terminal 1:
```text
[INFO] [battery_guard_node]: BatteryGuardNode active (Python). Monitoring threshold: 15.0%
[WARN] [battery_guard_node]: Battery level critically low (12.5%)! Requesting CHARGING mode...
[ERROR] [battery_guard_node]: Mode service not available to trigger charging!
```
*(The warning confirms the custom `RobotStatus` message was deserialized and evaluated successfully!)*

---

## 🛠️ Troubleshooting

| Issue | Cause | Fix |
| :--- | :--- | :--- |
| `ModuleNotFoundError: ros2_learning_interfaces` | Package not compiled or overlay not sourced | Run `colcon build --packages-select ros2_learning_interfaces` and source `install/setup.bash` |
| Message field names don't match | Mismatch between `.msg` definition and python script | Verify field names with `ros2 interface show ros2_learning_interfaces/msg/RobotStatus` |

---

⬅️ **Back to:** [Lesson 08: Custom ROS 2 Interfaces](../README.md)
