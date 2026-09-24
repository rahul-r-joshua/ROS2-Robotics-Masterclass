# Lesson 10 Solution: Autonomous Capstone Safety Watchdog (Python & C++)

**Author & Maintainer:** **Rahul Ramasamy**  
- **GitHub:** [https://github.com/rahul-r-joshua](https://github.com/rahul-r-joshua)  
- **Portfolio:** [https://rahul-r-joshua.github.io/portfolio/](https://rahul-r-joshua.github.io/portfolio/)  
- **LinkedIn:** [https://www.linkedin.com/in/rahul-ramasamy-in/](https://www.linkedin.com/in/rahul-ramasamy-in/)  
- **Email:** [rahul.r.joshua123@gmail.com](mailto:rahul.r.joshua123@gmail.com)  

---

## 🎯 Solution Purpose

In commercial autonomous delivery robotics, vehicles must not be allowed to run until complete battery exhaustion or operate with low voltage across motor drivers.

This solution implements `CapstoneSafetyWatchdog`, an autonomous safety supervisor that:
1. Subscribes to `/robot/status` (`RobotStatus.msg`).
2. Monitors the continuous battery percentage drain.
3. Once battery level drops below a safety threshold (default 20.0%), it calls `/robot/set_mode` with `EMERGENCY_STOP`.
4. The delivery robot intercepts the E-stop, immediately aborts any active delivery action, stops wheel locomotion, and enters a fail-safe state until an operator sends a `RESET` command.

Implementations are provided in both **Python** (`safety_watchdog_node.py`) and **C++** (`safety_watchdog_node.cpp`).

---

## 📂 File Location & Creation Commands

### Step 1: Open Terminal and Create Solution Folder
```bash
mkdir -p ~/ros2_basics_ws/src/ros2_learning_capstone/solutions
cd ~/ros2_basics_ws/src/ros2_learning_capstone/solutions
```

---

### Step 2: Python Solution (`safety_watchdog_node.py`)
```bash
touch safety_watchdog_node.py
chmod +x safety_watchdog_node.py
gedit safety_watchdog_node.py &
```

Paste the complete Python code:

```python
#!/usr/bin/env python3
"""
Solution to Lesson 10 Capstone Challenge:
Autonomous Safety Watchdog Node (Python).
Monitors /robot/status telemetry and triggers emergency stop
if battery drops below safety threshold (e.g. 20%) or anomalous state occurs.

Author: Rahul Ramasamy
"""

import rclpy
from rclpy.node import Node
from rclpy.qos import QoSProfile, QoSDurabilityPolicy, QoSReliabilityPolicy
from ros2_learning_interfaces.msg import RobotStatus
from ros2_learning_interfaces.srv import SetRobotMode


class CapstoneSafetyWatchdog(Node):
    def __init__(self, critical_battery: float = 20.0):
        super().__init__('capstone_safety_watchdog')
        self.critical_battery = critical_battery
        self.e_stop_sent = False

        status_qos = QoSProfile(
            depth=1,
            durability=QoSDurabilityPolicy.TRANSIENT_LOCAL,
            reliability=QoSReliabilityPolicy.RELIABLE
        )
        self.sub = self.create_subscription(
            RobotStatus,
            '/robot/status',
            self._status_cb,
            status_qos
        )
        self.cli_estop = self.create_client(SetRobotMode, '/robot/set_mode')
        self.get_logger().info(f"Safety Watchdog active (Python). Critical battery threshold: {self.critical_battery}%")

    def _status_cb(self, msg: RobotStatus):
        if msg.battery_percentage <= self.critical_battery and not self.e_stop_sent and not msg.emergency_stop:
            self.get_logger().error(
                f"[WATCHDOG] Battery critically low ({msg.battery_percentage:.1f}%)! Enforcing EMERGENCY STOP!"
            )
            self._trigger_estop()

    def _trigger_estop(self):
        if not self.cli_estop.wait_for_service(timeout_sec=2.0):
            return

        req = SetRobotMode.Request()
        req.mode = 'EMERGENCY_STOP'
        self.e_stop_sent = True
        future = self.cli_estop.call_async(req)
        future.add_done_callback(self._estop_response)

    def _estop_response(self, future):
        res = future.result()
        if res and res.success:
            self.get_logger().warn(f"[WATCHDOG CONFIRMED] Robot halted: {res.message}")


def main(args=None):
    rclpy.init(args=args)
    node = CapstoneSafetyWatchdog()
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

### Step 3: C++ Solution (`safety_watchdog_node.cpp`)
```bash
touch safety_watchdog_node.cpp
gedit safety_watchdog_node.cpp &
```

Paste the complete C++ code:

```cpp
/**
 * Solution to Lesson 10 Capstone Challenge:
 * Autonomous Safety Watchdog Node (C++).
 * Monitors /robot/status telemetry and triggers emergency stop
 * if battery drops below safety threshold (e.g. 20%) or anomalous state occurs.
 *
 * Author: Rahul Ramasamy
 */

#include <chrono>
#include <memory>
#include "rclcpp/rclcpp.hpp"
#include "ros2_learning_interfaces/msg/robot_status.hpp"
#include "ros2_learning_interfaces/srv/set_robot_mode.hpp"

using namespace std::chrono_literals;

class CapstoneSafetyWatchdog : public rclcpp::Node
{
public:
  explicit CapstoneSafetyWatchdog(double critical_battery = 20.0)
  : Node("capstone_safety_watchdog"), critical_battery_(critical_battery), estop_sent_(false)
  {
    sub_ = this->create_subscription<ros2_learning_interfaces::msg::RobotStatus>(
      "/robot/status", 10,
      std::bind(&CapstoneSafetyWatchdog::status_callback, this, std::placeholders::_1));

    cli_estop_ = this->create_client<ros2_learning_interfaces::srv::SetRobotMode>("/robot/set_mode");

    RCLCPP_INFO(
      this->get_logger(),
      "Safety Watchdog (C++) active. Critical battery threshold: %.1f%%",
      critical_battery_);
  }

private:
  void status_callback(const ros2_learning_interfaces::msg::RobotStatus::SharedPtr msg)
  {
    if (msg->battery_percentage <= critical_battery_ && !estop_sent_ && !msg->emergency_stop) {
      RCLCPP_ERROR(
        this->get_logger(),
        "[WATCHDOG] Battery critically low (%.1f%%)! Enforcing EMERGENCY STOP!",
        msg->battery_percentage);
      trigger_estop();
    }
  }

  void trigger_estop()
  {
    if (!cli_estop_->wait_for_service(2s)) {
      return;
    }

    auto req = std::make_shared<ros2_learning_interfaces::srv::SetRobotMode::Request>();
    req->mode = "EMERGENCY_STOP";
    estop_sent_ = true;

    cli_estop_->async_send_request(
      req,
      [this](rclcpp::Client<ros2_learning_interfaces::srv::SetRobotMode>::SharedFuture future) {
        auto res = future.get();
        if (res && res->success) {
          RCLCPP_WARN(this->get_logger(), "[WATCHDOG CONFIRMED] Robot halted: %s", res->message.c_str());
        }
      });
  }

  double critical_battery_;
  bool estop_sent_;
  rclcpp::Subscription<ros2_learning_interfaces::msg::RobotStatus>::SharedPtr sub_;
  rclcpp::Client<ros2_learning_interfaces::srv::SetRobotMode>::SharedPtr cli_estop_;
};

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<CapstoneSafetyWatchdog>();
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
colcon build --symlink-install --packages-select ros2_learning_capstone
source ~/ros2_basics_ws/install/setup.bash
```

---

## 🚀 Execution & Verification (Multi-Terminal)

### Option 1: Python Safety Watchdog Pipeline

#### Terminal 1 — Launch Python Delivery Robot System
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 launch ros2_learning_capstone virtual_delivery_robot.launch.py movement_speed:=2.0
```

#### Terminal 2 — Run Python Safety Watchdog Node
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_capstone safety_watchdog_node_py
```

---

### Option 2: C++ Safety Watchdog Pipeline

#### Terminal 1 — Launch C++ Delivery Robot System
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 launch ros2_learning_capstone virtual_delivery_robot_cpp.launch.py movement_speed:=2.0
```

#### Terminal 2 — Run C++ Safety Watchdog Node
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_capstone safety_watchdog_node_cpp
```

---

### Terminal 3: Reset & Resume After Safety Interlock

#### Step 1: Reset Robot to Clear Emergency Stop
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_capstone emergency_stop_client RESET
```

#### Step 2: Resume Autonomous Mission
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_capstone emergency_stop_client RESUME
```

---

## 🛠️ Troubleshooting

| Issue | Cause | Fix |
| :--- | :--- | :--- |
| Watchdog cannot connect to `/robot/set_mode` | `delivery_robot_node` not running | Launch `virtual_delivery_robot.launch.py` first |
| Robot continues moving after low battery | Watchdog threshold set lower than current battery | Test with threshold: `critical_battery=95.0` |

---

⬅️ **Back to:** [Lesson 10: Capstone Delivery Robot](../README.md)
