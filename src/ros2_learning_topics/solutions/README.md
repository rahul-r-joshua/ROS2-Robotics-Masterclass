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

```bash
mkdir -p ~/ros2_basics_ws/src/ros2_learning_topics/solutions
cd ~/ros2_basics_ws/src/ros2_learning_topics/solutions
touch cmd_vel_multiplexer.py && chmod +x cmd_vel_multiplexer.py
gedit cmd_vel_multiplexer.py &
```

```python
#!/usr/bin/env python3
"""
Solution to Lesson 02 Challenge:
Command Velocity Multiplexer Node (Python).
Switches between autonomous navigation (/robot/nav_cmd_vel) and manual teleoperation
(/robot/teleop_cmd_vel) based on the /robot/enable_autonomous flag, routing commands
to /robot/cmd_vel.

Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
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

```bash
mkdir -p ~/ros2_basics_ws/src/ros2_learning_topics/include/ros2_learning_topics
cd ~/ros2_basics_ws/src/ros2_learning_topics/include/ros2_learning_topics
touch cmd_vel_multiplexer.hpp
gedit cmd_vel_multiplexer.hpp &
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

```bash
mkdir -p ~/ros2_basics_ws/src/ros2_learning_topics/solutions
cd ~/ros2_basics_ws/src/ros2_learning_topics/solutions
touch cmd_vel_multiplexer.cpp
gedit cmd_vel_multiplexer.cpp &
```
```cpp
/**
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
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

```bash
mkdir -p ~/ros2_basics_ws/src/ros2_learning_topics/solutions
cd ~/ros2_basics_ws/src/ros2_learning_topics/solutions
touch velocity_filter_node.py && chmod +x velocity_filter_node.py
gedit velocity_filter_node.py &
```

```python
#!/usr/bin/env python3
"""
Solution to Lesson 02 Challenge:
Velocity Safety Filter Node.
Subscribes to '/robot/cmd_vel', limits linear and angular speed,
and republishes safe commands to '/robot/safe_cmd_vel'.

Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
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
        node.get_logger().info("Filter node stopped.")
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

```bash
mkdir -p ~/ros2_basics_ws/src/ros2_learning_topics/include/ros2_learning_topics
cd ~/ros2_basics_ws/src/ros2_learning_topics/include/ros2_learning_topics
touch velocity_filter_node.hpp
gedit velocity_filter_node.hpp &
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

```bash
mkdir -p ~/ros2_basics_ws/src/ros2_learning_topics/solutions
cd ~/ros2_basics_ws/src/ros2_learning_topics/solutions
touch velocity_filter_node.cpp
gedit velocity_filter_node.cpp &
```
```cpp
/**
 * @file velocity_filter_node.cpp
 * @brief Solution to Lesson 02 Challenge: Velocity Safety Filter in C++
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#include "ros2_learning_topics/velocity_filter_node.hpp"
#include <cmath>

namespace ros2_learning_topics
{

VelocityFilterNode::VelocityFilterNode(double max_linear, double max_angular)
: Node("velocity_filter_node_cpp"),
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

> [!CAUTION]
> **Run Either Option A OR Option B in Terminal 1 (Not Both)**
>
> Both `cmd_vel_multiplexer` and `cmd_vel_multiplexer_cpp` publish to `/robot/cmd_vel`. Run only one of them in Terminal 1, and press `Ctrl+C` before testing Challenge 2 below.

#### Terminal 1 — Option A: Run Multiplexer Node (Python)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_topics cmd_vel_multiplexer
```
*What this runs:* Starts the Python velocity multiplexer, which starts in autonomous mode and listens for commands on `/robot/nav_cmd_vel`, `/robot/teleop_cmd_vel`, and `/robot/enable_autonomous`.

*Expected Output:*
```text
[INFO] [<timestamp>] [cmd_vel_multiplexer]: CmdVelMultiplexer (Python) active. Routing commands to /robot/cmd_vel.
[INFO] [<timestamp>] [cmd_vel_multiplexer]: [MUX ROUTE: AUTO] Passing autonomous navigation command
[INFO] [<timestamp>] [cmd_vel_multiplexer]: [MUX SWITCH] Autonomous Mode is now: DISABLED (TELEOP PRIORITY)
```
*What the output means:* The first line shows the switch is ready; once Terminal 2 sends autonomous commands it logs `[MUX ROUTE: AUTO]`, and when Terminal 4 flips the switch it logs `[MUX SWITCH]`.

#### Terminal 1 — Option B: Run Multiplexer Node (C++)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_topics cmd_vel_multiplexer_cpp
```
*What this runs:* Starts the C++ version of the velocity multiplexer with the exact same topic-switching behavior as Option A.

*Expected Output:*
```text
[INFO] [<timestamp>] [cmd_vel_multiplexer_cpp]: CmdVelMultiplexer (C++) active. Routing commands to /robot/cmd_vel.
[INFO] [<timestamp>] [cmd_vel_multiplexer_cpp]: [MUX ROUTE: AUTO] Passing nav command
[INFO] [<timestamp>] [cmd_vel_multiplexer_cpp]: [MUX SWITCH] Autonomous Mode is now: DISABLED (TELEOP PRIORITY)
```
*What the output means:* `[cmd_vel_multiplexer_cpp]` boots up ready to route autonomous commands first, then switches to manual teleop when told by `/robot/enable_autonomous`.

#### Terminal 2 — Publish Autonomous Nav Cmd
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 topic pub -r 5 /robot/nav_cmd_vel geometry_msgs/msg/Twist "{linear: {x: 1.0}}"
```
*What this runs:* Pretends to be an autonomous navigation planner by sending a `1.0 m/s` forward command on `/robot/nav_cmd_vel` 5 times per second (`-r 5`).

*Expected Output:*
```text
publisher: beginning loop
publishing #1: geometry_msgs.msg.Twist(linear=geometry_msgs.msg.Vector3(x=1.0, y=0.0, z=0.0), angular=geometry_msgs.msg.Vector3(x=0.0, y=0.0, z=0.0))

publishing #2: geometry_msgs.msg.Twist(linear=geometry_msgs.msg.Vector3(x=1.0, y=0.0, z=0.0), angular=geometry_msgs.msg.Vector3(x=0.0, y=0.0, z=0.0))
```
*What the output means:* Each `publishing #N` block confirms a new `Twist` message with `x=1.0` was sent out; while autonomous mode is enabled, Terminal 1 forwards these to `/robot/cmd_vel`.

#### Terminal 3 — Echo Routed Output
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 topic echo /robot/cmd_vel
```
*What this checks:* Watches the output topic `/robot/cmd_vel` in real time to verify which input the multiplexer is letting through.

*Expected Output:*
```text
linear:
  x: 1.0
  y: 0.0
  z: 0.0
angular:
  x: 0.0
  y: 0.0
  z: 0.0
---
```
*What the output means:* Seeing `x: 1.0` confirms the multiplexer is passing Terminal 2's autonomous commands through to `/robot/cmd_vel` (and once you switch to teleop in Terminal 4, these messages stop arriving from `/robot/nav_cmd_vel`).

#### Terminal 4 — Switch to Manual Teleop
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 topic pub --once -w 0 /robot/enable_autonomous std_msgs/msg/Bool "{data: false}"
```
*What this runs:* Sends a single `false` boolean message (`--once`) to `/robot/enable_autonomous` to flip the multiplexer from autonomous mode to manual teleoperation.

*Expected Output:*
```text
publisher: beginning loop
publishing #1: std_msgs.msg.Bool(data=False)
```
*What the output means:* One message (`data=False`) was published and the command exits cleanly; immediately check Terminal 1 to see `[MUX SWITCH] Autonomous Mode is now: DISABLED (TELEOP PRIORITY)`.

---

### Testing Challenge 2 (Safety Filter):

> [!CAUTION]
> **Stop Challenge 1 First & Pick One Option per Terminal**
>
> Stop `cmd_vel_multiplexer*` from Challenge 1 first (`Ctrl+C`), then launch **either** Python or C++ in Terminal 1 (`velocity_publisher*`) and **either** Python or C++ in Terminal 2 (`velocity_filter_node*`).

#### Terminal 1 — Option A: Run Velocity Publisher (Python)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_topics velocity_publisher
```
*What this runs:* Starts the Python velocity publisher, sending oscillating speeds on `/robot/cmd_vel` that climb up to `0.70 m/s` linear and `0.30 rad/s` angular (higher than the safety filter limits).

*Expected Output:*
```text
[INFO] [<timestamp>] [velocity_publisher]: VelocityPublisher active on '/robot/cmd_vel' at 5.0 Hz.
[INFO] [<timestamp>] [velocity_publisher]: Sent /robot/cmd_vel -> Linear X: 0.52 m/s, Angular Z: 0.30 rad/s
[INFO] [<timestamp>] [velocity_publisher]: Sent /robot/cmd_vel -> Linear X: 0.54 m/s, Angular Z: 0.29 rad/s
[INFO] [<timestamp>] [velocity_publisher]: Sent /robot/cmd_vel -> Linear X: 0.56 m/s, Angular Z: 0.29 rad/s
```
*What the output means:* Notice how `Linear X` rises above `0.55 m/s` (and `Angular Z` starts above `0.25 rad/s`), giving the safety filter unsafe speeds to clamp down.

#### Terminal 1 — Option B: Run Velocity Publisher (C++)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_topics velocity_publisher_cpp
```
*What this runs:* Starts the C++ version of the velocity publisher, sending the same 5 Hz speed wave onto `/robot/cmd_vel`.

*Expected Output:*
```text
[INFO] [<timestamp>] [velocity_publisher_cpp]: VelocityPublisher (C++) active on '/robot/cmd_vel' at 5.0 Hz.
[INFO] [<timestamp>] [velocity_publisher_cpp]: Sent /robot/cmd_vel (C++) -> Linear X: 0.52 m/s, Angular Z: 0.30 rad/s
[INFO] [<timestamp>] [velocity_publisher_cpp]: Sent /robot/cmd_vel (C++) -> Linear X: 0.54 m/s, Angular Z: 0.29 rad/s
[INFO] [<timestamp>] [velocity_publisher_cpp]: Sent /robot/cmd_vel (C++) -> Linear X: 0.56 m/s, Angular Z: 0.29 rad/s
```
*What the output means:* Just like Option A, this C++ node feeds raw speed commands into `/robot/cmd_vel` at 5 messages per second.

#### Terminal 2 — Option A: Run Filter Node (Python)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_topics velocity_filter_node
```
*What this runs:* Starts the Python safety filter, which reads `/robot/cmd_vel`, caps linear speed at `0.55 m/s` and angular speed at `0.25 rad/s`, and publishes the safe speed to `/robot/safe_cmd_vel`.

*Expected Output:*
```text
[INFO] [<timestamp>] [velocity_filter_node]: VelocityFilterNode active: Clamping linear <= 0.55 m/s, angular <= 0.25 rad/s
[WARN] [<timestamp>] [velocity_filter_node]: Clamping linear speed from 0.56 to 0.55 m/s!
[WARN] [<timestamp>] [velocity_filter_node]: Clamping linear speed from 0.58 to 0.55 m/s!
```
*What the output means:* Every `[WARN]` line tells you the filter caught a speed command that was too fast (`0.56`, `0.58`, ...) and safely trimmed it back down to `0.55 m/s`.

#### Terminal 2 — Option B: Run Filter Node (C++)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_topics velocity_filter_node_cpp
```
*What this runs:* Starts the C++ safety filter node, performing the exact same speed clamping from `/robot/cmd_vel` to `/robot/safe_cmd_vel`.

*Expected Output (Terminal 2):*
```text
[INFO] [<timestamp>] [velocity_filter_node_cpp]: VelocityFilterNode (C++) active: Clamping linear <= 0.55 m/s, angular <= 0.25 rad/s
[WARN] [<timestamp>] [velocity_filter_node_cpp]: Clamping linear speed from 0.56 to 0.55 m/s!
[WARN] [<timestamp>] [velocity_filter_node_cpp]: Clamping linear speed from 0.58 to 0.55 m/s!
```
*What the output means:* The C++ filter enforces the same `0.55 m/s` linear and `0.25 rad/s` angular speed guardrails and logs a warning whenever it clamps an unsafe value.

#### Terminal 3 — Echo Clamped Safe Velocity
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 topic echo /robot/safe_cmd_vel
```
*What this checks:* Prints the filtered messages coming out on `/robot/safe_cmd_vel` so you can verify no unsafe speeds get through.

*Expected Output:*
```text
linear:
  x: 0.55
  y: 0.0
  z: 0.0
angular:
  x: 0.0
  y: 0.0
  z: 0.10870732634300202
---
```
*What the output means:* Even when Terminal 1 sends `0.56`–`0.70 m/s`, `linear.x` here never goes above `0.55` (and `angular.z` never exceeds `0.25`), proving the safety filter is protecting the robot.

---

### Challenge 2 Solution (Topic Introspection via CLI):

#### Measure Publishing Frequency (Hz):
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 topic hz /robot/cmd_vel
```
*What this checks:* Measures how often messages are published to `/robot/cmd_vel` in messages per second (Hz).

*Expected Output:*
```text
average rate: 4.999
	min: 0.200s max: 0.200s std dev: 0.00014s window: 6
```
*What the output means:* `4.999` messages per second (about `0.200s` between each message) confirms the publisher is running steadily at 5 Hz.

#### Measure Topic Bandwidth (bytes/sec):
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 topic bw /robot/cmd_vel
```
*What this checks:* Measures how much network data (bytes per second) `/robot/cmd_vel` uses while streaming.

*Expected Output:*
```text
Subscribed to [/robot/cmd_vel]
265 B/s from 5 messages
	Message size mean: 52 B min: 52 B max: 52 B
```
*What the output means:* Each `Twist` message is `52 B` (52 bytes), so sending 5 of them per second uses only ~`260`–`265 B/s` of bandwidth.

---

⬅️ **Back to:** [Lesson 02: Topics & Velocity Control](../README.md)
