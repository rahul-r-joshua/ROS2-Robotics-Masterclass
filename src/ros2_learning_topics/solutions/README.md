# Lesson 02 Solutions: Velocity Multiplexer & Safety Filter (Python & C++)

**Author & Maintainer:** **Rahul Ramasamy**  
- **GitHub:** [https://github.com/rahul-r-joshua](https://github.com/rahul-r-joshua)  
- **Portfolio:** [https://rahul-r-joshua.github.io/portfolio/](https://rahul-r-joshua.github.io/portfolio/)  
- **LinkedIn:** [https://www.linkedin.com/in/rahul-ramasamy-in/](https://www.linkedin.com/in/rahul-ramasamy-in/)  
- **Email:** [rahul.r.joshua123@gmail.com](mailto:rahul.r.joshua123@gmail.com)  

---

## 🎯 Solution Overview

Lesson 02 provides two distinct challenge solutions demonstrating advanced ROS 2 pub/sub stream manipulation:

1. **Command Velocity Multiplexer (`CmdVelMultiplexer`)**: Dynamically switches between autonomous navigation (`/robot/nav_cmd_vel`) and manual teleoperation (`/robot/teleop_cmd_vel`) using a boolean switch topic (`/robot/enable_autonomous`), publishing the routed command to `/robot/cmd_vel`.
2. **Velocity Safety Filter (`VelocityFilterNode`)**: An inline safety watchdog that intercepts raw velocity commands on `/robot/cmd_vel`, clamps linear speed ($\le 0.55$ m/s) and angular speed ($\le 0.25$ rad/s), and publishes safe commands to `/robot/safe_cmd_vel`.

Both solutions are implemented in **Python** (`rclpy`) and **C++** (`rclcpp`).

---

## 📂 Challenge 1: Command Velocity Multiplexer

### 1. Python Solution (`solutions/cmd_vel_multiplexer.py`)

```python
#!/usr/bin/env python3
"""
Solution to Lesson 02 Challenge:
Command Velocity Multiplexer Node (Python).
Switches between autonomous navigation (/robot/nav_cmd_vel) and manual teleoperation
(/robot/teleop_cmd_vel) based on the /robot/enable_autonomous flag, routing commands
to /robot/cmd_vel.

Author: Rahul Ramasamy
"""

import rclpy
from rclpy.executors import ExternalShutdownException
from rclpy.node import Node
from geometry_msgs.msg import Twist
from std_msgs.msg import Bool


class CmdVelMultiplexer(Node):
    def __init__(self):
        super().__init__('cmd_vel_multiplexer')

        self.autonomous_enabled = True

        # Publisher for routed velocity commands
        self.pub_cmd_vel = self.create_publisher(Twist, '/robot/cmd_vel', 10)

        # Subscribers
        self.sub_nav = self.create_subscription(
            Twist,
            '/robot/nav_cmd_vel',
            self._nav_callback,
            10
        )
        self.sub_teleop = self.create_subscription(
            Twist,
            '/robot/teleop_cmd_vel',
            self._teleop_callback,
            10
        )
        self.sub_select = self.create_subscription(
            Bool,
            '/robot/enable_autonomous',
            self._select_callback,
            10
        )

        self.get_logger().info('CmdVelMultiplexer (Python) active. Routing commands to /robot/cmd_vel.')

    def _nav_callback(self, msg: Twist):
        if self.autonomous_enabled:
            self.pub_cmd_vel.publish(msg)
            self.get_logger().info('[MUX ROUTE: AUTO] Passing autonomous navigation command')

    def _teleop_callback(self, msg: Twist):
        if not self.autonomous_enabled:
            self.pub_cmd_vel.publish(msg)
            self.get_logger().info('[MUX ROUTE: TELEOP] Passing manual teleoperation command')

    def _select_callback(self, msg: Bool):
        self.autonomous_enabled = msg.data
        mode_str = 'ENABLED (AUTO PRIORITY)' if self.autonomous_enabled else 'DISABLED (TELEOP PRIORITY)'
        self.get_logger().info(f'[MUX SWITCH] Autonomous Mode is now: {mode_str}')


def main(args=None):
    rclpy.init(args=args)
    node = CmdVelMultiplexer()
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

### 2. C++ Solution

#### Header File (`include/ros2_learning_topics/cmd_vel_multiplexer.hpp`)
```cpp
#pragma once

#include <memory>
#include "rclcpp/rclcpp.hpp"
#include "geometry_msgs/msg/twist.hpp"
#include "std_msgs/msg/bool.hpp"

namespace ros2_learning_topics
{

class CmdVelMultiplexer : public rclcpp::Node
{
public:
  CmdVelMultiplexer();

private:
  void nav_callback(const geometry_msgs::msg::Twist::SharedPtr msg);
  void teleop_callback(const geometry_msgs::msg::Twist::SharedPtr msg);
  void select_callback(const std_msgs::msg::Bool::SharedPtr msg);

  rclcpp::Publisher<geometry_msgs::msg::Twist>::SharedPtr pub_cmd_vel_;
  rclcpp::Subscription<geometry_msgs::msg::Twist>::SharedPtr sub_nav_;
  rclcpp::Subscription<geometry_msgs::msg::Twist>::SharedPtr sub_teleop_;
  rclcpp::Subscription<std_msgs::msg::Bool>::SharedPtr sub_select_;
  bool autonomous_enabled_;
};

}  // namespace ros2_learning_topics
```

#### Implementation File (`solutions/cmd_vel_multiplexer.cpp`)
```cpp
/**
 * @file cmd_vel_multiplexer.cpp
 * @brief Solution to Lesson 02 Challenge: Command Velocity Multiplexer in C++
 * @author Rahul Ramasamy
 */

#include "ros2_learning_topics/cmd_vel_multiplexer.hpp"

namespace ros2_learning_topics
{

CmdVelMultiplexer::CmdVelMultiplexer()
: Node("cmd_vel_multiplexer_cpp"), autonomous_enabled_(true)
{
  pub_cmd_vel_ = this->create_publisher<geometry_msgs::msg::Twist>("/robot/cmd_vel", 10);

  sub_nav_ = this->create_subscription<geometry_msgs::msg::Twist>(
    "/robot/nav_cmd_vel",
    10,
    std::bind(&CmdVelMultiplexer::nav_callback, this, std::placeholders::_1));

  sub_teleop_ = this->create_subscription<geometry_msgs::msg::Twist>(
    "/robot/teleop_cmd_vel",
    10,
    std::bind(&CmdVelMultiplexer::teleop_callback, this, std::placeholders::_1));

  sub_select_ = this->create_subscription<std_msgs::msg::Bool>(
    "/robot/enable_autonomous",
    10,
    std::bind(&CmdVelMultiplexer::select_callback, this, std::placeholders::_1));

  RCLCPP_INFO(this->get_logger(), "CmdVelMultiplexer (C++) active. Routing commands to /robot/cmd_vel.");
}

void CmdVelMultiplexer::nav_callback(const geometry_msgs::msg::Twist::SharedPtr msg)
{
  if (autonomous_enabled_) {
    pub_cmd_vel_->publish(*msg);
    RCLCPP_INFO(this->get_logger(), "[MUX ROUTE: AUTO] Passing nav command");
  }
}

void CmdVelMultiplexer::teleop_callback(const geometry_msgs::msg::Twist::SharedPtr msg)
{
  if (!autonomous_enabled_) {
    pub_cmd_vel_->publish(*msg);
    RCLCPP_INFO(this->get_logger(), "[MUX ROUTE: TELEOP] Passing manual command");
  }
}

void CmdVelMultiplexer::select_callback(const std_msgs::msg::Bool::SharedPtr msg)
{
  autonomous_enabled_ = msg->data;
  RCLCPP_INFO(
    this->get_logger(),
    "[MUX SWITCH] Autonomous Mode is now: %s",
    autonomous_enabled_ ? "ENABLED" : "DISABLED (TELEOP PRIORITY)");
}

}  // namespace ros2_learning_topics

int main(int argc, char * argv[])
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<ros2_learning_topics::CmdVelMultiplexer>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
```

---

## 📂 Challenge 2: Velocity Safety Filter

### 1. Python Solution (`solutions/velocity_filter_node.py`)

```python
#!/usr/bin/env python3
"""
Solution to Lesson 02 Challenge:
Velocity Safety Filter Node (Python).
Subscribes to '/robot/cmd_vel', limits linear and angular speed,
and republishes safe commands to '/robot/safe_cmd_vel'.

Author: Rahul Ramasamy
"""

import rclpy
from rclpy.executors import ExternalShutdownException
from rclpy.node import Node
from geometry_msgs.msg import Twist


class VelocityFilterNode(Node):
    def __init__(self, max_linear_speed: float = 0.55, max_angular_speed: float = 0.25):
        super().__init__('velocity_filter_node')
        self.max_linear_speed = max_linear_speed
        self.max_angular_speed = max_angular_speed

        # Input subscriber
        self.sub = self.create_subscription(
            Twist,
            '/robot/cmd_vel',
            self._filter_callback,
            10
        )

        # Output publisher for filtered safe velocity
        self.pub = self.create_publisher(
            Twist,
            '/robot/safe_cmd_vel',
            10
        )

        self.get_logger().info(
            f"VelocityFilterNode active: Clamping linear <= {self.max_linear_speed} m/s, "
            f"angular <= {self.max_angular_speed} rad/s"
        )

    def _filter_callback(self, raw_cmd: Twist):
        safe_cmd = Twist()

        # Check and clamp linear speed
        if raw_cmd.linear.x > self.max_linear_speed:
            self.get_logger().warn(
                f"Clamping linear speed from {raw_cmd.linear.x:.2f} to {self.max_linear_speed:.2f} m/s!"
            )
            safe_cmd.linear.x = self.max_linear_speed
        elif raw_cmd.linear.x < -self.max_linear_speed:
            safe_cmd.linear.x = -self.max_linear_speed
        else:
            safe_cmd.linear.x = raw_cmd.linear.x

        # Check and clamp angular speed
        if abs(raw_cmd.angular.z) > self.max_angular_speed:
            sign = 1.0 if raw_cmd.angular.z > 0 else -1.0
            safe_cmd.angular.z = sign * self.max_angular_speed
        else:
            safe_cmd.angular.z = raw_cmd.angular.z

        # Publish the safe command
        self.pub.publish(safe_cmd)


def main(args=None):
    rclpy.init(args=args)
    node = VelocityFilterNode()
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

### 2. C++ Solution

#### Header File (`include/ros2_learning_topics/velocity_filter_node.hpp`)
```cpp
#pragma once

#include <memory>
#include "rclcpp/rclcpp.hpp"
#include "geometry_msgs/msg/twist.hpp"

namespace ros2_learning_topics
{

class VelocityFilterNode : public rclcpp::Node
{
public:
  VelocityFilterNode(double max_linear = 0.55, double max_angular = 0.25);

private:
  void filter_callback(const geometry_msgs::msg::Twist::SharedPtr raw_cmd);

  double max_linear_speed_;
  double max_angular_speed_;
  rclcpp::Subscription<geometry_msgs::msg::Twist>::SharedPtr sub_;
  rclcpp::Publisher<geometry_msgs::msg::Twist>::SharedPtr pub_;
};

}  // namespace ros2_learning_topics
```

#### Implementation File (`solutions/velocity_filter_node.cpp`)
```cpp
/**
 * @file velocity_filter_node.cpp
 * @brief Solution to Lesson 02 Challenge: Velocity Safety Filter in C++
 * @author Rahul Ramasamy
 */

#include "ros2_learning_topics/velocity_filter_node.hpp"
#include <cmath>

namespace ros2_learning_topics
{

VelocityFilterNode::VelocityFilterNode(double max_linear, double max_angular)
: Node("velocity_filter_node"),
  max_linear_speed_(max_linear),
  max_angular_speed_(max_angular)
{
  sub_ = this->create_subscription<geometry_msgs::msg::Twist>(
    "/robot/cmd_vel",
    10,
    std::bind(&VelocityFilterNode::filter_callback, this, std::placeholders::_1));

  pub_ = this->create_publisher<geometry_msgs::msg::Twist>("/robot/safe_cmd_vel", 10);

  RCLCPP_INFO(this->get_logger(),
    "VelocityFilterNode (C++) active: Clamping linear <= %.2f m/s, angular <= %.2f rad/s",
    max_linear_speed_, max_angular_speed_);
}

void VelocityFilterNode::filter_callback(const geometry_msgs::msg::Twist::SharedPtr raw_cmd)
{
  geometry_msgs::msg::Twist safe_cmd;

  // Check and clamp linear speed
  if (raw_cmd->linear.x > max_linear_speed_) {
    RCLCPP_WARN(this->get_logger(),
      "Clamping linear speed from %.2f to %.2f m/s!",
      raw_cmd->linear.x, max_linear_speed_);
    safe_cmd.linear.x = max_linear_speed_;
  } else if (raw_cmd->linear.x < -max_linear_speed_) {
    safe_cmd.linear.x = -max_linear_speed_;
  } else {
    safe_cmd.linear.x = raw_cmd->linear.x;
  }

  // Check and clamp angular speed
  if (std::abs(raw_cmd->angular.z) > max_angular_speed_) {
    double sign = (raw_cmd->angular.z > 0.0) ? 1.0 : -1.0;
    safe_cmd.angular.z = sign * max_angular_speed_;
  } else {
    safe_cmd.angular.z = raw_cmd->angular.z;
  }

  pub_->publish(safe_cmd);
}

}  // namespace ros2_learning_topics

int main(int argc, char * argv[])
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<ros2_learning_topics::VelocityFilterNode>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
```

---

## 🔨 Build & Sourcing Instructions

```bash
cd ~/ros2_basics_ws
source /opt/ros/humble/setup.bash
colcon build --symlink-install --packages-select ros2_learning_topics
source ~/ros2_basics_ws/install/setup.bash
```

---

## 🚀 Execution & Verification (Multi-Terminal)

### Testing Challenge 1 (Multiplexer):

#### Terminal 1 — Option A: Run Multiplexer Node (Python)
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_topics cmd_vel_multiplexer
```

#### Terminal 1 — Option B: Run Multiplexer Node (C++)
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_topics cmd_vel_multiplexer_cpp
```

#### Terminal 2 — Publish Autonomous Nav Cmd
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 topic pub -r 5 /robot/nav_cmd_vel geometry_msgs/msg/Twist "{linear: {x: 1.0}}"
```

#### Terminal 3 — Echo Routed Output
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 topic echo /robot/cmd_vel
```

#### Terminal 4 — Switch to Manual Teleop
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 topic pub --once -w 0 /robot/enable_autonomous std_msgs/msg/Bool "{data: false}"
```

---

### Testing Challenge 2 (Safety Filter):

#### Terminal 1 — Option A: Run Velocity Publisher (Python)
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_topics velocity_publisher
```

#### Terminal 1 — Option B: Run Velocity Publisher (C++)
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_topics velocity_publisher_cpp
```

#### Terminal 2 — Option A: Run Filter Node (Python)
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_topics velocity_filter_node
```

#### Terminal 2 — Option B: Run Filter Node (C++)
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_topics velocity_filter_node_cpp
```

#### Terminal 3 — Echo Clamped Safe Velocity
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 topic echo /robot/safe_cmd_vel
```

---

⬅️ **Back to:** [Lesson 02: Topics & Velocity Control](../README.md)
