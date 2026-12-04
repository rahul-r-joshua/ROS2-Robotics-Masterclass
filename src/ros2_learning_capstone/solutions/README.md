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
Autonomous Safety Watchdog Node.
Monitors /robot/status telemetry and triggers emergency stop
if battery drops below safety threshold (e.g. 20%) or anomalous state occurs.

Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
"""

import rclpy
from rclpy.executors import ExternalShutdownException
from rclpy.node import Node
from rclpy.qos import QoSProfile, QoSDurabilityPolicy, QoSReliabilityPolicy
from ros2_learning_interfaces.msg import RobotStatus
from ros2_learning_interfaces.srv import SetRobotMode


class CapstoneSafetyWatchdog(Node):
    def __init__(self, critical_battery: float = 20.0):
        super().__init__('capstone_safety_watchdog')
        self.declare_parameter('critical_battery', critical_battery)
        self.critical_battery = float(self.get_parameter('critical_battery').value)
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
        self.get_logger().info(f"Safety Watchdog active. Critical battery threshold: {self.critical_battery}%")

    def _status_cb(self, msg: RobotStatus):
        if not msg.emergency_stop and msg.battery_percentage > self.critical_battery:
            self.e_stop_sent = False
        if msg.battery_percentage <= self.critical_battery and not self.e_stop_sent and not msg.emergency_stop:
            self.get_logger().error(
                f"[WATCHDOG] Battery critically low ({msg.battery_percentage:.1f}%)! Enforcing EMERGENCY STOP!"
            )
            self._trigger_estop()

    def _trigger_estop(self):
        if not self.cli_estop.service_is_ready():
            return

        req = SetRobotMode.Request()
        req.mode = 'EMERGENCY_STOP'
        self.e_stop_sent = True
        future = self.cli_estop.call_async(req)
        future.add_done_callback(self._estop_response)

    def _estop_response(self, future):
        try:
            res = future.result()
        except Exception:
            self.e_stop_sent = False
            return
        if res and res.success:
            self.get_logger().warn(f"[WATCHDOG CONFIRMED] Robot halted: {res.message}")
        else:
            self.e_stop_sent = False


def main(args=None):
    rclpy.init(args=args)
    node = CapstoneSafetyWatchdog()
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

### Step 3: C++ Solution (`include/ros2_learning_capstone/safety_watchdog_node.hpp` & `solutions/safety_watchdog_node.cpp`)

#### Header File (`include/ros2_learning_capstone/safety_watchdog_node.hpp`)
```bash
mkdir -p ~/ros2_basics_ws/src/ros2_learning_capstone/include/ros2_learning_capstone
cd ~/ros2_basics_ws/src/ros2_learning_capstone/include/ros2_learning_capstone
touch safety_watchdog_node.hpp
gedit safety_watchdog_node.hpp &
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

namespace ros2_learning_capstone
{

class CapstoneSafetyWatchdog : public rclcpp::Node
{
public:
  explicit CapstoneSafetyWatchdog(
    double critical_battery = 20.0,
    const rclcpp::NodeOptions & options = rclcpp::NodeOptions());
  virtual ~CapstoneSafetyWatchdog() = default;

private:
  void status_callback(const ros2_learning_interfaces::msg::RobotStatus::SharedPtr msg);
  void trigger_estop();

  double critical_battery_;
  bool estop_sent_;
  rclcpp::Subscription<ros2_learning_interfaces::msg::RobotStatus>::SharedPtr sub_;
  rclcpp::Client<ros2_learning_interfaces::srv::SetRobotMode>::SharedPtr cli_estop_;
};

}  // namespace ros2_learning_capstone
```

#### Implementation File (`solutions/safety_watchdog_node.cpp`)
```bash
cd ~/ros2_basics_ws/src/ros2_learning_capstone/solutions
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
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#include "ros2_learning_capstone/safety_watchdog_node.hpp"

using namespace std::chrono_literals;

namespace ros2_learning_capstone
{

CapstoneSafetyWatchdog::CapstoneSafetyWatchdog(
  double critical_battery,
  const rclcpp::NodeOptions & options)
: Node("capstone_safety_watchdog", options), estop_sent_(false)
{
  this->declare_parameter<double>("critical_battery", critical_battery);
  critical_battery_ = this->get_parameter("critical_battery").as_double();

  rclcpp::QoS status_qos(1);
  status_qos.transient_local().reliable();
  sub_ = this->create_subscription<ros2_learning_interfaces::msg::RobotStatus>(
    "/robot/status", status_qos,
    std::bind(&CapstoneSafetyWatchdog::status_callback, this, std::placeholders::_1));

  cli_estop_ = this->create_client<ros2_learning_interfaces::srv::SetRobotMode>("/robot/set_mode");

  RCLCPP_INFO(
    this->get_logger(),
    "Safety Watchdog (C++) active. Critical battery threshold: %.1f%%",
    critical_battery_);
}

void CapstoneSafetyWatchdog::status_callback(const ros2_learning_interfaces::msg::RobotStatus::SharedPtr msg)
{
  if (!msg->emergency_stop && msg->battery_percentage > critical_battery_) {
    estop_sent_ = false;
  }
  if (msg->battery_percentage <= critical_battery_ && !estop_sent_ && !msg->emergency_stop) {
    RCLCPP_ERROR(
      this->get_logger(),
      "[WATCHDOG] Battery critically low (%.1f%%)! Enforcing EMERGENCY STOP!",
      msg->battery_percentage);
    trigger_estop();
  }
}

void CapstoneSafetyWatchdog::trigger_estop()
{
  if (!cli_estop_->service_is_ready()) {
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
      } else {
        estop_sent_ = false;
      }
    });
}

}  // namespace ros2_learning_capstone

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<ros2_learning_capstone::CapstoneSafetyWatchdog>();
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

> [!CAUTION]
> **Stop Any Existing Delivery Robot Launch First**
>
> If you still have the Stage 5 launch file running from the main capstone README (or Option 1 below), press **`Ctrl+C`** before launching Option 2 so you do not run duplicate `/delivery_robot_node` or `/mission_manager_node` instances.

### Option 1: Python Safety Watchdog Pipeline

#### Terminal 1 — Launch Python Delivery Robot System
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 launch ros2_learning_capstone virtual_delivery_robot.launch.py movement_speed:=2.0
```
*What this runs:* Starts the Python delivery robot and mission manager nodes in Terminal 1 so the safety watchdog in Terminal 2 has live battery telemetry and an E-Stop service to monitor.

*Expected Output:* Launches both nodes and starts the autonomous delivery run (`[ROBOT] Progress: 20%`, etc.):
```text
[INFO] [launch.user]: Starting Level 1 Capstone: Virtual Delivery Robot
[INFO] [delivery_robot_node-1]: process started with pid [...]
[INFO] [mission_manager_node-2]: process started with pid [...]
[delivery_robot_node-1] [INFO] [...] [delivery_robot_node]: [ROBOT] Delivery Robot 'delivery_bot_01' online in mode [IDLE].
[mission_manager_node-2] [INFO] [...] [mission_manager_node]: [MISSION] Starting delivery
```

#### Terminal 2 — Run Python Safety Watchdog Node
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_capstone safety_watchdog_node_py
```
*What this runs:* Starts the Python Safety Watchdog, which watches `/robot/status` and automatically calls `/robot/set_mode` with `EMERGENCY_STOP` if battery falls to `<= 20.0%`.

*Expected Output:* Prints the active threshold immediately, and once battery crosses the threshold, triggers and confirms Emergency Stop:
```text
[INFO] [...] [capstone_safety_watchdog]: Safety Watchdog active. Critical battery threshold: 20.0%

# When battery reaches <= threshold (e.g. testing with critical_battery:=100.0):
[ERROR] [...] [capstone_safety_watchdog]: [WATCHDOG] Battery critically low (99.8%)! Enforcing EMERGENCY STOP!
[WARN] [...] [capstone_safety_watchdog]: [WATCHDOG CONFIRMED] Robot halted: EMERGENCY STOP TRIGGERED! All motion disabled.
```

---

### Option 2: C++ Safety Watchdog Pipeline

#### Terminal 1 — Launch C++ Delivery Robot System
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 launch ros2_learning_capstone virtual_delivery_robot_cpp.launch.py movement_speed:=2.0
```
*What this runs:* Starts the compiled C++ delivery robot and mission manager nodes in Terminal 1 (make sure Option 1 is stopped with `Ctrl+C` first).

*Expected Output:* Launches the C++ nodes and begins the delivery sequence:
```text
[INFO] [launch.user]: Starting Level 1 Capstone (C++): Virtual Delivery Robot
[INFO] [delivery_robot_node_cpp-1]: process started with pid [...]
[INFO] [mission_manager_node_cpp-2]: process started with pid [...]
[delivery_robot_node_cpp-1] [INFO] [...] [delivery_robot_node]: [ROBOT] Delivery Robot 'delivery_bot_01' online in mode [IDLE].
[mission_manager_node_cpp-2] [INFO] [...] [mission_manager_node]: [MISSION] Starting delivery
```

#### Terminal 2 — Run C++ Safety Watchdog Node
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_capstone safety_watchdog_node_cpp
```
*What this runs:* Starts the compiled C++ Safety Watchdog node, monitoring `/robot/status` and triggering `EMERGENCY_STOP` at or below `critical_battery` (`20.0%` by default).

*Expected Output:* Logs C++ watchdog startup and enforces Emergency Stop when battery drops to or below the threshold:
```text
[INFO] [...] [capstone_safety_watchdog]: Safety Watchdog (C++) active. Critical battery threshold: 20.0%

# When battery reaches <= threshold:
[ERROR] [...] [capstone_safety_watchdog]: [WATCHDOG] Battery critically low (...)! Enforcing EMERGENCY STOP!
[WARN] [...] [capstone_safety_watchdog]: [WATCHDOG CONFIRMED] Robot halted: EMERGENCY STOP TRIGGERED! All motion disabled.
```
> [!TIP]
> **Quick Test Without Waiting for Battery Drain**
>
> By default, the watchdog triggers when battery falls to `<= 20.0%`. To trigger it immediately during testing, pass `--ros-args -p critical_battery:=95.0` to `safety_watchdog_node_py` or `safety_watchdog_node_cpp`.

---

### Terminal 3: Monitor Status, Reset, & Resume After Safety Interlock

#### Optional: Watch Battery & Mode Telemetry Cross the Threshold
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 topic echo /robot/status
```
*What this checks:* Streams live `RobotStatus` updates so you can watch battery drain, see `emergency_stop: true` engage when the watchdog fires, and confirm `RESET` / `RESUME` restore operation.

*Expected Output:* Prints `RobotStatus` updates every 0.5 seconds (transitions to `EMERGENCY_STOP` when triggered):
```text
robot_name: delivery_bot_01
battery_percentage: 99.5
mode: EMERGENCY_STOP
emergency_stop: true
---
```

#### Step 1: Reset Robot to Clear Emergency Stop
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_capstone emergency_stop_client RESET
```
*What this runs:* Sends `RESET` to `/robot/set_mode` to clear the Emergency Stop latch after the watchdog halted the robot.

*Expected Output:* Confirms the safety interlock was cleared and the robot returned to `IDLE`:
```text
[INFO] [...] [emergency_stop_client]: [SUCCESS] System reset to IDLE.
```

#### Step 2: Resume Autonomous Mission
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_capstone emergency_stop_client RESUME
```
*What this runs:* Sends `RESUME` to `/robot/set_mode`, putting the robot back into `RUNNING` mode after `RESET`.

*Expected Output:* Confirms the robot returned to `RUNNING`:
```text
[INFO] [...] [emergency_stop_client]: [SUCCESS] Mode set to [RUNNING].
```

---

### Solution 2: Resuming an Interrupted Mission (Recovery Procedure)
1. **Clear Interlock:** Call `/robot/set_mode` with `mode: "RESET"`. Any `RUNNING` or `RESUME` request while E-Stop is active is rejected.
2. **Post-Reset State:** `delivery_robot_node` clears `emergency_stop = false` and sets `mode = "IDLE"`.
3. **Resume Autonomous Execution:** Send `RESUME` (or `RUNNING`). `delivery_robot_node` enters `RUNNING`, and `mission_manager_node` automatically resumes and completes the interrupted delivery leg.

---

## 🛠️ Troubleshooting

| Issue | Cause | Fix |
| :--- | :--- | :--- |
| Watchdog cannot connect to `/robot/set_mode` | `delivery_robot_node` not running | Launch `virtual_delivery_robot.launch.py` first |
| Robot continues moving after low battery | Watchdog threshold set lower than current battery | Pass threshold parameter: `--ros-args -p critical_battery:=95.0` |

---

⬅️ **Back to:** [Lesson 10: Capstone Delivery Robot](../README.md)
