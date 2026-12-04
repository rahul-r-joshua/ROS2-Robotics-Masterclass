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

```bash
mkdir -p ~/ros2_basics_ws/src/ros2_learning_nodes/solutions
cd ~/ros2_basics_ws/src/ros2_learning_nodes/solutions
touch second_node.py && chmod +x second_node.py
gedit second_node.py &
```

File: [`solutions/second_node.py`](second_node.py)

```python
#!/usr/bin/env python3
"""
Solution to Lesson 01 Challenge:
Creating an independent second node with a unique name, custom logging, and faster timer.

Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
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

```bash
cd ~/ros2_basics_ws/src/ros2_learning_nodes/solutions
touch second_node_cpp.cpp
gedit second_node_cpp.cpp &
```

File: [`solutions/second_node_cpp.cpp`](second_node_cpp.cpp)

```cpp
/**
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

// Copyright 2026 Rahul Ramasamy
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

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
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_nodes hello_node
```
*What this runs:* Starts the primary Python node (`/hello_node`) so we have a baseline node already running on the graph.

*Expected Output:*
```text
[INFO] [<timestamp>] [hello_node]: Hello Rahul! Welcome to ROS 2 Robotics Learning Lab.
[INFO] [<timestamp>] [hello_node]: Heartbeat interval set to 1.0 second(s).
[INFO] [<timestamp>] [hello_node]: Heartbeat #1 - ROS 2 is running smoothly.
```
*What the output means:* `hello_node` is alive and printing a heartbeat once per second while we launch the challenge nodes in other terminals.

### Terminal 2 — Option A: Run Python Solution via `ros2 run`
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_nodes second_node
```
*What this runs:* Starts the Python solution node (`sensor_monitor_node`), which checks status twice per second (2.0 Hz) under its own unique node name.

*Expected Output:*
```text
[INFO] [<timestamp>] [sensor_monitor_node]: Initialized sensor_monitor_node with update rate 2.0 Hz
[INFO] [<timestamp>] [sensor_monitor_node]: [sensor_monitor_node] Sensor check cycle #1 - Status: HEALTHY
[INFO] [<timestamp>] [sensor_monitor_node]: [sensor_monitor_node] Sensor check cycle #2 - Status: HEALTHY
```
*What the output means:* Because its name is `[sensor_monitor_node]` instead of `[hello_node]`, it runs smoothly alongside Terminal 1 without any name clash and logs twice every second.

### Terminal 2 — Option B: Run Python Solution via Direct Script Execution
```bash
source ~/ros2_basics_ws/install/setup.bash
python3 ~/ros2_basics_ws/src/ros2_learning_nodes/solutions/second_node.py
```
*What this runs:* Runs the exact same Python solution file directly with `python3` instead of `ros2 run` (useful for quick testing without picking a `ros2 run` alias).

*Expected Output:*
```text
[INFO] [<timestamp>] [sensor_monitor_node]: Initialized sensor_monitor_node with update rate 2.0 Hz
[INFO] [<timestamp>] [sensor_monitor_node]: [sensor_monitor_node] Sensor check cycle #1 - Status: HEALTHY
[INFO] [<timestamp>] [sensor_monitor_node]: [sensor_monitor_node] Sensor check cycle #2 - Status: HEALTHY
```
*What the output means:* It produces the identical `[sensor_monitor_node]` logs at 2.0 Hz—only pick one of Options A, B, or C in Terminal 2 so they don't collide with each other.

### Terminal 2 — Option C: Run Python Solution via `_py` Alias
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_nodes second_node_py
```
*What this runs:* Runs the Python solution node using the `_py` alias name so it is easy to distinguish from the C++ executable.

*Expected Output:*
```text
[INFO] [<timestamp>] [sensor_monitor_node]: Initialized sensor_monitor_node with update rate 2.0 Hz
[INFO] [<timestamp>] [sensor_monitor_node]: [sensor_monitor_node] Sensor check cycle #1 - Status: HEALTHY
[INFO] [<timestamp>] [sensor_monitor_node]: [sensor_monitor_node] Sensor check cycle #2 - Status: HEALTHY
```
*What the output means:* Launches the same Python `sensor_monitor_node` as Option A and logs `HEALTHY` every 0.5 seconds.

### Terminal 3: Run C++ Solution Node
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_nodes second_node_cpp
```
*What this runs:* Starts the C++ version of the challenge node (`sensor_monitor_node_cpp`), which also runs at 2.0 Hz (every 500 ms).

*Expected Output:*
```text
[INFO] [<timestamp>] [sensor_monitor_node_cpp]: Initialized sensor_monitor_node_cpp at 2.0 Hz
[INFO] [<timestamp>] [sensor_monitor_node_cpp]: [sensor_monitor_node_cpp] Sensor check cycle #1 - Status: HEALTHY
[INFO] [<timestamp>] [sensor_monitor_node_cpp]: [sensor_monitor_node_cpp] Sensor check cycle #2 - Status: HEALTHY
```
*What the output means:* Its node name `[sensor_monitor_node_cpp]` is distinct from both `/hello_node` and `/sensor_monitor_node`, so all three nodes can run at the same time.

### Terminal 4: Inspect Active Graph
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 node list
```
*What this checks:* Asks ROS 2 to list every active node running across Terminals 1, 2, and 3.

*Expected Output:*
```text
/hello_node
/sensor_monitor_node
/sensor_monitor_node_cpp
```
*What the output means:* All three nodes appear with unique names, confirming they run simultaneously and independently without graph collisions.

---

### Solution 2: Concurrent Graph Introspection & CLI Node Remapping

Running two nodes with the exact same name causes duplicate-node collisions on the DDS graph. Remap the second instance via `--ros-args -r __node:=...`:

#### Terminal 1: Run default `hello_node`
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_nodes hello_node
```
*What this runs:* Starts the first copy of `hello_node` using its default name `/hello_node`.

*Expected Output:*
```text
[INFO] [<timestamp>] [hello_node]: Hello Rahul! Welcome to ROS 2 Robotics Learning Lab.
[INFO] [<timestamp>] [hello_node]: Heartbeat interval set to 1.0 second(s).
[INFO] [<timestamp>] [hello_node]: Heartbeat #1 - ROS 2 is running smoothly.
```
*What the output means:* The first terminal owns the name `[hello_node]` and logs its heartbeat once per second.

#### Terminal 2: Run second instance remapped to a unique node name
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_nodes hello_node --ros-args -r __node:=hello_node_instance_2
```
*What this runs:* Starts a second copy of the exact same `hello_node` program, but uses `-r __node:=hello_node_instance_2` to rename it on the fly.

*Expected Output:*
```text
[INFO] [<timestamp>] [hello_node_instance_2]: Hello Rahul! Welcome to ROS 2 Robotics Learning Lab.
[INFO] [<timestamp>] [hello_node_instance_2]: Heartbeat interval set to 1.0 second(s).
[INFO] [<timestamp>] [hello_node_instance_2]: Heartbeat #1 - ROS 2 is running smoothly.
```
*What the output means:* Notice the brackets now say `[hello_node_instance_2]` instead of `[hello_node]`—we changed the node's identity from the command line without editing any code!

#### Terminal 3: Verify both distinct nodes exist on the graph
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 node list
```
*What this checks:* Lists all active nodes on the ROS 2 network to confirm both instances are visible side by side.

*Expected Output:*
```text
/hello_node
/hello_node_instance_2
```
*What the output means:* ROS 2 sees two separate nodes (`/hello_node` and `/hello_node_instance_2`) instead of a duplicate-name conflict.

---

## 🛠️ Troubleshooting

| Issue | Cause | Fix |
| :--- | :--- | :--- |
| `Node name already in use` | Running two instances of a node with the exact same name | Ensure every node initialized with `super().__init__('unique_name')` has a distinct name |

---

⬅️ **Back to:** [Lesson 01: Basics & Nodes](../README.md)
