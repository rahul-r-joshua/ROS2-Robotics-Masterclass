# Lesson 05 Solution: Strict Limits Robot Node with E-Stop Interlock (Python & C++)

**Author:** Rahul Ramasamy  
- **GitHub:** [https://github.com/rahul-r-joshua](https://github.com/rahul-r-joshua)  
- **Portfolio:** [https://rahul-r-joshua.github.io/portfolio/](https://rahul-r-joshua.github.io/portfolio/)  
- **LinkedIn:** [https://www.linkedin.com/in/rahul-ramasamy-in/](https://www.linkedin.com/in/rahul-ramasamy-in/)  
- **Email:** rahul.r.joshua123@gmail.com  

---

## 🎯 Solution Overview

The Lesson 05 Challenge implements defensive parameter safety interlocks:
1. When `emergency_stop_triggered` is set to `true`, the node automatically forces `enabled = false` and `max_speed = 0.0`.
2. Any subsequent attempt to set `max_speed > 0.0` while `emergency_stop_triggered` remains active is defensively rejected with a detailed error message.
3. Maximum speed is strictly clamped between `0.0` and `2.0` m/s.

---

## 📂 Source Code Implementation

### 1. Python Solution (`solutions/strict_limits_node.py`)

```bash
mkdir -p ~/ros2_basics_ws/src/ros2_learning_parameters/solutions
cd ~/ros2_basics_ws/src/ros2_learning_parameters/solutions
touch strict_limits_node.py && chmod +x strict_limits_node.py
gedit strict_limits_node.py &
```

```python
#!/usr/bin/env python3
"""
Solution to Lesson 05 Challenge:
Strict Limits Robot Node with Emergency Stop interlock parameter.

Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
"""

import rclpy
from rclpy.executors import ExternalShutdownException
from rclpy.node import Node
from rcl_interfaces.msg import SetParametersResult


class StrictLimitsRobotNode(Node):
    def __init__(self):
        super().__init__('strict_limits_robot_node')

        # Declare parameters
        self.declare_parameter('robot_name', 'sentinel_rover')
        self.declare_parameter('max_speed', 1.0)
        self.declare_parameter('enabled', True)
        self.declare_parameter('emergency_stop_triggered', False)

        self.robot_name = self.get_parameter('robot_name').value
        self.max_speed = self.get_parameter('max_speed').value
        self.enabled = self.get_parameter('enabled').value
        self.e_stop = self.get_parameter('emergency_stop_triggered').value

        self.add_on_set_parameters_callback(self._validate_params)
        self.timer = self.create_timer(1.0, self._tick)

        self.get_logger().info(f"StrictLimitsRobotNode running: {self.robot_name}, E-Stop: {self.e_stop}")

    def _tick(self):
        if self.e_stop:
            self.get_logger().error(f"[{self.robot_name}] HARD EMERGENCY STOP ACTIVE! Movement locked.")
        elif not self.enabled:
            self.get_logger().warn(f"[{self.robot_name}] System disabled.")
        else:
            self.get_logger().info(f"[{self.robot_name}] System nominal. Speed limit: {self.max_speed:.1f} m/s")

    def _validate_params(self, params):
        result = SetParametersResult(successful=True)
        next_e_stop = self.e_stop
        next_max_speed = self.max_speed
        next_enabled = self.enabled
        next_robot_name = self.robot_name

        for p in params:
            if p.name == 'emergency_stop_triggered':
                next_e_stop = p.value
            elif p.name == 'enabled':
                next_enabled = p.value
            elif p.name == 'robot_name':
                next_robot_name = p.value
            elif p.name == 'max_speed':
                if p.value < 0.0 or p.value > 2.0:
                    result.successful = False
                    result.reason = "Strict limit exceeded: speed must be between 0.0 and 2.0 m/s."
                    return result
                next_max_speed = p.value

        if next_e_stop and next_max_speed > 0.0:
            # Triggering E-Stop forces speed to 0; reject explicit speed increases while E-Stop stays active
            if any(p.name == 'max_speed' for p in params):
                result.successful = False
                result.reason = "Cannot increase speed while Emergency Stop is active!"
                return result
        if next_e_stop and next_enabled and any(p.name == 'enabled' for p in params):
            result.successful = False
            result.reason = "Cannot enable robot while Emergency Stop is active!"
            return result

        self.e_stop = next_e_stop
        self.robot_name = next_robot_name
        if self.e_stop:
            self.enabled = False
            self.max_speed = 0.0
            self.get_logger().error("EMERGENCY STOP TRIGGERED! Disabling robot immediately.")
        else:
            self.enabled = next_enabled
            self.max_speed = next_max_speed
        return result


def main(args=None):
    rclpy.init(args=args)
    node = StrictLimitsRobotNode()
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

### 2. C++ Solution (`include/ros2_learning_parameters/strict_limits_node.hpp` & `solutions/strict_limits_node.cpp`)

#### 2.1 Header File (`include/ros2_learning_parameters/strict_limits_node.hpp`)

```bash
mkdir -p ~/ros2_basics_ws/src/ros2_learning_parameters/include/ros2_learning_parameters
cd ~/ros2_basics_ws/src/ros2_learning_parameters/include/ros2_learning_parameters
touch strict_limits_node.hpp
gedit strict_limits_node.hpp &
```

```cpp
/**
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#pragma once

#include <memory>
#include <string>
#include <vector>
#include "rclcpp/rclcpp.hpp"
#include "rcl_interfaces/msg/set_parameters_result.hpp"

namespace ros2_learning_parameters
{

class StrictLimitsRobotNode : public rclcpp::Node
{
public:
  StrictLimitsRobotNode();

private:
  void tick();
  rcl_interfaces::msg::SetParametersResult validate_params(
    const std::vector<rclcpp::Parameter> & params);

  std::string robot_name_;
  double max_speed_;
  bool enabled_;
  bool e_stop_;
  rclcpp::TimerBase::SharedPtr timer_;
  OnSetParametersCallbackHandle::SharedPtr param_callback_handle_;
};

}  // namespace ros2_learning_parameters
```

#### 2.2 Implementation File (`solutions/strict_limits_node.cpp`)

```bash
cd ~/ros2_basics_ws/src/ros2_learning_parameters/solutions
touch strict_limits_node.cpp
gedit strict_limits_node.cpp &
```

```cpp
/**
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#include "ros2_learning_parameters/strict_limits_node.hpp"

using namespace std::chrono_literals;

namespace ros2_learning_parameters
{

StrictLimitsRobotNode::StrictLimitsRobotNode()
: Node("strict_limits_robot_node")
{
  this->declare_parameter<std::string>("robot_name", "sentinel_rover");
  this->declare_parameter<double>("max_speed", 1.0);
  this->declare_parameter<bool>("enabled", true);
  this->declare_parameter<bool>("emergency_stop_triggered", false);

  robot_name_ = this->get_parameter("robot_name").as_string();
  max_speed_ = this->get_parameter("max_speed").as_double();
  enabled_ = this->get_parameter("enabled").as_bool();
  e_stop_ = this->get_parameter("emergency_stop_triggered").as_bool();

  param_callback_handle_ = this->add_on_set_parameters_callback(
    std::bind(&StrictLimitsRobotNode::validate_params, this, std::placeholders::_1));

  timer_ = this->create_wall_timer(1s, std::bind(&StrictLimitsRobotNode::tick, this));

  RCLCPP_INFO(this->get_logger(), "StrictLimitsRobotNode running (C++): %s, E-Stop: %s",
    robot_name_.c_str(), e_stop_ ? "true" : "false");
}

void StrictLimitsRobotNode::tick()
{
  if (e_stop_) {
    RCLCPP_ERROR(this->get_logger(), "[%s] HARD EMERGENCY STOP ACTIVE! Movement locked.", robot_name_.c_str());
  } else if (!enabled_) {
    RCLCPP_WARN(this->get_logger(), "[%s] System disabled.", robot_name_.c_str());
  } else {
    RCLCPP_INFO(this->get_logger(), "[%s] System nominal. Speed limit: %.1f m/s", robot_name_.c_str(), max_speed_);
  }
}

rcl_interfaces::msg::SetParametersResult StrictLimitsRobotNode::validate_params(
  const std::vector<rclcpp::Parameter> & params)
{
  rcl_interfaces::msg::SetParametersResult result;
  result.successful = true;

  bool next_e_stop = e_stop_;
  double next_max_speed = max_speed_;
  bool next_enabled = enabled_;
  std::string next_robot_name = robot_name_;
  bool speed_set = false;
  bool enabled_set = false;

  for (const auto & p : params) {
    if (p.get_name() == "emergency_stop_triggered") {
      next_e_stop = p.as_bool();
    } else if (p.get_name() == "enabled") {
      next_enabled = p.as_bool();
      enabled_set = true;
    } else if (p.get_name() == "robot_name") {
      next_robot_name = p.as_string();
    } else if (p.get_name() == "max_speed") {
      double val = p.as_double();
      if (val < 0.0 || val > 2.0) {
        result.successful = false;
        result.reason = "Strict limit exceeded: speed must be between 0.0 and 2.0 m/s.";
        return result;
      }
      next_max_speed = val;
      speed_set = true;
    }
  }

  if (next_e_stop && speed_set && next_max_speed > 0.0) {
    result.successful = false;
    result.reason = "Cannot increase speed while Emergency Stop is active!";
    return result;
  }
  if (next_e_stop && enabled_set && next_enabled) {
    result.successful = false;
    result.reason = "Cannot enable robot while Emergency Stop is active!";
    return result;
  }

  e_stop_ = next_e_stop;
  robot_name_ = next_robot_name;
  if (e_stop_) {
    enabled_ = false;
    max_speed_ = 0.0;
    RCLCPP_ERROR(this->get_logger(), "EMERGENCY STOP TRIGGERED! Disabling robot immediately.");
  } else {
    enabled_ = next_enabled;
    max_speed_ = next_max_speed;
  }
  return result;
}

}  // namespace ros2_learning_parameters

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<ros2_learning_parameters::StrictLimitsRobotNode>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
```

---

## 🚀 Execution Commands

> [!IMPORTANT]
> **Run Either Option A OR Option B in Terminal 1**
>
> Both Python and C++ versions register as `/strict_limits_robot_node`. Stop the first one with `Ctrl+C` before running the other.

> [!TIP]
> **Why Test Step B After Triggering E-Stop?**
>
> Once `emergency_stop_triggered` is set to `true` in Step A, the interlock forces `max_speed` to `0.0` and `enabled` to `false`. Step B intentionally tries to raise `max_speed` to `1.5` so you can verify that the safety callback rejects unsafe speed updates while E-Stop is active.

### Terminal 1 — Option A: Run Strict Limits Node (Python)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_parameters strict_limits_node_py
```
*What this runs:* Starts the Python safety-interlock node (`sentinel_rover`) with E-Stop off (`False`) and logs its `1.0 m/s` speed limit every second.
*Expected Output:*
```text
[INFO] [strict_limits_robot_node]: StrictLimitsRobotNode running: sentinel_rover, E-Stop: False
[INFO] [strict_limits_robot_node]: [sentinel_rover] System nominal. Speed limit: 1.0 m/s
```

### Terminal 1 — Option B: Run Strict Limits Node (C++)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_parameters strict_limits_node_cpp
```
*What this runs:* Starts the C++ version of the same safety-interlock node (`sentinel_rover`) with identical behavior (`E-Stop: false`).
*Expected Output:*
```text
[INFO] [strict_limits_robot_node]: StrictLimitsRobotNode running (C++): sentinel_rover, E-Stop: false
[INFO] [strict_limits_robot_node]: [sentinel_rover] System nominal. Speed limit: 1.0 m/s
```

### Terminal 2 — Step A: Trigger Emergency Stop
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 param set /strict_limits_robot_node emergency_stop_triggered true
```
*What this runs:* Turns on the Emergency Stop switch; Terminal 1 immediately drops speed to `0.0`, disables the robot, and prints `[ERROR] ... HARD EMERGENCY STOP ACTIVE!`.
*Expected Output:*
```text
Set parameter successful
```

### Terminal 2 — Step B: Attempt Speed Increase (Rejection Test)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 param set /strict_limits_robot_node max_speed 1.5
```
*What this runs:* Tries to raise `max_speed` to `1.5` while E-Stop is active; the safety callback blocks the change so the robot stays safely stopped.
*Expected Output:*
```text
Setting parameter failed: Cannot increase speed while Emergency Stop is active!
```

---

⬅️ **Back to:** [Lesson 05: Dynamic Parameters & YAML](../README.md)
