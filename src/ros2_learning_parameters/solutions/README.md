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
```python
#!/usr/bin/env python3
"""
Solution to Lesson 05 Challenge:
Strict Limits Robot Node with Emergency Stop interlock parameter.

Author: Rahul Ramasamy
"""

import rclpy
from rclpy.node import Node
from rcl_interfaces.msg import SetParametersResult


class StrictLimitsRobotNode(Node):
    def __init__(self):
        super().__init__('strict_limits_robot_node')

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

        self.get_logger().info(f"StrictLimitsRobotNode running (Python): {self.robot_name}, E-Stop: {self.e_stop}")

    def _tick(self):
        if self.e_stop:
            self.get_logger().error(f"[{self.robot_name}] HARD EMERGENCY STOP ACTIVE! Movement locked.")
        elif not self.enabled:
            self.get_logger().warn(f"[{self.robot_name}] System disabled.")
        else:
            self.get_logger().info(f"[{self.robot_name}] System nominal. Speed limit: {self.max_speed:.1f} m/s")

    def _validate_params(self, params):
        result = SetParametersResult(successful=True)
        for p in params:
            if p.name == 'emergency_stop_triggered':
                self.e_stop = p.value
                if self.e_stop:
                    self.enabled = False
                    self.max_speed = 0.0
                    self.get_logger().error("EMERGENCY STOP TRIGGERED! Disabling robot immediately.")
            elif p.name == 'max_speed':
                if self.e_stop and p.value > 0.0:
                    result.successful = False
                    result.reason = "Cannot increase speed while Emergency Stop is active!"
                    return result
                if p.value < 0.0 or p.value > 2.0:
                    result.successful = False
                    result.reason = "Strict limit exceeded: speed must be between 0.0 and 2.0 m/s."
                    return result
                self.max_speed = p.value
        return result


def main(args=None):
    rclpy.init(args=args)
    node = StrictLimitsRobotNode()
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

### 2. C++ Solution (`solutions/strict_limits_node.cpp`)
```cpp
/**
 * @file strict_limits_node.cpp
 * @brief Solution to Lesson 05 Challenge in C++: Strict Limits Robot Node with Emergency Stop interlock
 * @author Rahul Ramasamy
 */

#include <chrono>
#include <memory>
#include <string>
#include <vector>
#include "rclcpp/rclcpp.hpp"
#include "rcl_interfaces/msg/set_parameters_result.hpp"

using namespace std::chrono_literals;

class StrictLimitsRobotNode : public rclcpp::Node
{
public:
  StrictLimitsRobotNode()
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

private:
  void tick()
  {
    if (e_stop_) {
      RCLCPP_ERROR(this->get_logger(), "[%s] HARD EMERGENCY STOP ACTIVE! Movement locked.", robot_name_.c_str());
    } else if (!enabled_) {
      RCLCPP_WARN(this->get_logger(), "[%s] System disabled.", robot_name_.c_str());
    } else {
      RCLCPP_INFO(this->get_logger(), "[%s] System nominal. Speed limit: %.1f m/s", robot_name_.c_str(), max_speed_);
    }
  }

  rcl_interfaces::msg::SetParametersResult validate_params(
    const std::vector<rclcpp::Parameter> & params)
  {
    rcl_interfaces::msg::SetParametersResult result;
    result.successful = true;

    for (const auto & p : params) {
      if (p.get_name() == "emergency_stop_triggered") {
        e_stop_ = p.as_bool();
        if (e_stop_) {
          enabled_ = false;
          max_speed_ = 0.0;
          RCLCPP_ERROR(this->get_logger(), "EMERGENCY STOP TRIGGERED! Disabling robot immediately.");
        }
      } else if (p.get_name() == "max_speed") {
        if (e_stop_ && p.as_double() > 0.0) {
          result.successful = false;
          result.reason = "Cannot increase speed while Emergency Stop is active!";
          return result;
        }
        if (p.as_double() < 0.0 || p.as_double() > 2.0) {
          result.successful = false;
          result.reason = "Strict limit exceeded: speed must be between 0.0 and 2.0 m/s.";
          return result;
        }
        max_speed_ = p.as_double();
      }
    }
    return result;
  }

  std::string robot_name_;
  double max_speed_;
  bool enabled_;
  bool e_stop_;
  rclcpp::TimerBase::SharedPtr timer_;
  OnSetParametersCallbackHandle::SharedPtr param_callback_handle_;
};

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<StrictLimitsRobotNode>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
```

---

## 🚀 Execution Commands

### Terminal 1 — Option A: Run Strict Limits Node (Python)
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_parameters strict_limits_node_py
```

### Terminal 1 — Option B: Run Strict Limits Node (C++)
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_parameters strict_limits_node_cpp
```

### Terminal 2 — Step A: Trigger Emergency Stop
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 param set /strict_limits_robot_node emergency_stop_triggered true
```

### Terminal 2 — Step B: Attempt Speed Increase (Rejection Test)
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 param set /strict_limits_robot_node max_speed 1.5
```

---

⬅️ **Back to:** [Lesson 05: Dynamic Parameters & YAML](../README.md)
