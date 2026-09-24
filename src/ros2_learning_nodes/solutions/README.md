# Lesson 01 Solution: Second Node with Unique Identity (Python & C++)

**Author & Maintainer:** **Rahul Ramasamy**  
- **GitHub:** [https://github.com/rahul-r-joshua](https://github.com/rahul-r-joshua)  
- **Portfolio:** [https://rahul-r-joshua.github.io/portfolio/](https://rahul-r-joshua.github.io/portfolio/)  
- **LinkedIn:** [https://www.linkedin.com/in/rahul-ramasamy-in/](https://www.linkedin.com/in/rahul-ramasamy-in/)  
- **Email:** [rahul.r.joshua123@gmail.com](mailto:rahul.r.joshua123@gmail.com)  

---

## 🎯 Solution Purpose

This challenge solution demonstrates creating an independent ROS 2 node (`sensor_monitor_node`) that runs concurrently alongside `hello_node` without name collisions in the ROS 2 graph. It highlights:
1. Subclassing `rclpy.node.Node` (Python) and `rclcpp::Node` (C++) with unique node names.
2. Configuring a custom timer frequency of 2.0 Hz (0.5-second period).
3. Maintaining state across timer callbacks using an instance counter.
4. Clean shutdown handling upon user interrupt.

Implementations are provided in both **Python** (`second_node.py`) and **C++** (`second_node_cpp.cpp`).

---

## 📂 Source Code Implementations

### 1. Python Solution (`solutions/second_node.py`)

File: [`solutions/second_node.py`](second_node.py)

```python
#!/usr/bin/env python3
"""
Solution to Lesson 01 Challenge:
Creating an independent second node with a unique name, custom logging, and faster timer.

Author: Rahul Ramasamy
"""

import rclpy
from rclpy.executors import ExternalShutdownException
from rclpy.node import Node


class SensorMonitorNode(Node):
    def __init__(self):
        # 1. Provide a unique node name to avoid graph collisions
        super().__init__('sensor_monitor_node')

        self.reading_count = 0
        # 2. Faster timer period: 0.5 seconds (2.0 Hz)
        self.period = 0.5

        self.get_logger().info(f"Initialized {self.get_name()} with update rate {1.0/self.period} Hz")
        self.timer = self.create_timer(self.period, self._monitor_callback)

    def _monitor_callback(self):
        self.reading_count += 1
        self.get_logger().info(f"[{self.get_name()}] Sensor check cycle #{self.reading_count} - Status: HEALTHY")


def main(args=None):
    rclpy.init(args=args)
    node = SensorMonitorNode()
    try:
        rclpy.spin(node)
    except (KeyboardInterrupt, ExternalShutdownException):
        node.get_logger().info("Shutting down sensor monitor...")
    finally:
        node.destroy_node()
        if rclpy.ok():
            rclpy.shutdown()


if __name__ == '__main__':
    main()
```

---

### 2. C++ Solution (`solutions/second_node_cpp.cpp`)

File: [`solutions/second_node_cpp.cpp`](second_node_cpp.cpp)

```cpp
/**
 * @file second_node_cpp.cpp
 * @brief Solution to Lesson 01 Challenge: Second Node in C++
 * @author Rahul Ramasamy
 */

#include <chrono>
#include <memory>
#include "rclcpp/rclcpp.hpp"

using namespace std::chrono_literals;

class SensorMonitorNodeCpp : public rclcpp::Node
{
public:
  SensorMonitorNodeCpp()
  : Node("sensor_monitor_node_cpp"),
    reading_count_(0)
  {
    RCLCPP_INFO(this->get_logger(), "Initialized sensor_monitor_node_cpp at 2.0 Hz");
    timer_ = this->create_wall_timer(
      500ms,
      std::bind(&SensorMonitorNodeCpp::monitor_callback, this));
  }

private:
  void monitor_callback()
  {
    reading_count_++;
    RCLCPP_INFO(
      this->get_logger(),
      "[sensor_monitor_node_cpp] Sensor check cycle #%zu - Status: HEALTHY",
      reading_count_);
  }

  rclcpp::TimerBase::SharedPtr timer_;
  size_t reading_count_;
};

int main(int argc, char * argv[])
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<SensorMonitorNodeCpp>();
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
colcon build --symlink-install --packages-select ros2_learning_nodes
source ~/ros2_basics_ws/install/setup.bash
```

---

## 🚀 Execution & Verification (Multi-Terminal)

### Terminal 1: Run Primary Node
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_nodes hello_node
```

### Terminal 2 — Option A: Run Python Solution via `ros2 run`
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_nodes second_node
```

### Terminal 2 — Option B: Run Python Solution via Direct Script Execution
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
python3 ~/ros2_basics_ws/src/ros2_learning_nodes/solutions/second_node.py
```

### Terminal 2 — Option C: Run Python Solution via `_py` Alias
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_nodes second_node_py
```

### Terminal 3: Run C++ Solution Node
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_nodes second_node_cpp
```

### Terminal 4: Inspect Active Graph
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 node list
```

**Expected Node List:**
```text
/hello_node
/sensor_monitor_node
```
Both nodes run simultaneously and independently without graph collisions.

---

## 🛠️ Troubleshooting

| Issue | Cause | Fix |
| :--- | :--- | :--- |
| `Node name already in use` | Running two instances of a node with the exact same name | Ensure every node initialized with `super().__init__('unique_name')` has a distinct name |

---

⬅️ **Back to:** [Lesson 01: Basics & Nodes](../README.md)
