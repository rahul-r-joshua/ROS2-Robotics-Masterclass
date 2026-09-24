# Lesson 01: ROS 2 Basics, Nodes & Graph Inspection (Python & C++)

**Author:** Rahul Ramasamy  
- **GitHub:** [https://github.com/rahul-r-joshua](https://github.com/rahul-r-joshua)  
- **Portfolio:** [https://rahul-r-joshua.github.io/portfolio/](https://rahul-r-joshua.github.io/portfolio/)  
- **LinkedIn:** [https://www.linkedin.com/in/rahul-ramasamy-in/](https://www.linkedin.com/in/rahul-ramasamy-in/)  
- **Email:** rahul.r.joshua123@gmail.com  

<div align="center">
  <img src="../../assets/gifs/lesson01_nodes_timers_hd.gif" alt="Lesson 01 Nodes and Timers Demonstration" width="100%"/>
</div>

---

## 🎯 Learning Objectives

By the end of this lesson, you will be able to:
1. Explain what ROS 2 is and how the computation graph coordinates distributed robotics software.
2. Define what a **Node** is and understand its role as an independent processing entity.
3. Write, compile, and execute a standard ROS 2 node in **Python** using `rclpy`.
4. Write, compile, and execute an equivalent object-oriented ROS 2 node in **C++** using `rclcpp`.
5. Use periodic timers (`create_wall_timer` / `create_timer`) to broadcast heartbeats at fixed frequencies.
6. Introspect active nodes on the computation graph using CLI tools (`ros2 node list`, `ros2 node info`).
7. Gracefully catch signals (`SIGINT` / `Ctrl+C`) and execute safe shutdown procedures.

---

## 🧠 Core Concepts: What is ROS 2 and What is a Node?

- **ROS 2 (Robot Operating System 2):** An open-source, modular robotics middleware framework built upon industry-standard Data Distribution Service (DDS). It provides hardware abstraction, device drivers, communication primitives (topics, services, actions, parameters), and tooling.
- **Node:** An isolated, single-purpose executable process on the ROS 2 graph. A mobile robot typically runs dozens of independent nodes simultaneously: one node reads LIDAR data, another computes wheel odometry, a third plans obstacle-free trajectories, and a fourth commands motor drivers.
- **Client Libraries:**
  - **`rclpy`:** Python client library, ideal for rapid prototyping, high-level mission management, and algorithmic scripting.
  - **`rclcpp`:** C++17 client library, providing zero-copy transfers, deterministic real-time performance, and multi-threaded execution.

---

## 📁 Package Architecture (Unified Python & C++)

`ros2_learning_nodes` is a unified hybrid ROS 2 package containing both Python and C++ implementations:

```text
ros2_learning_nodes/
├── CMakeLists.txt                              # CMake build & install definitions
├── package.xml                                 # Package metadata and dependencies
├── include/
│   └── ros2_learning_nodes/
│       ├── hello_node.hpp                      # C++ HelloNode header
│       ├── talker_node.hpp                     # C++ TalkerNode header
│       └── listener_node.hpp                   # C++ ListenerNode header
├── src/
│   ├── hello_node.cpp                          # C++ HelloNode implementation
│   ├── hello_node_main.cpp                     # C++ HelloNode entry point
│   ├── talker_node.cpp                         # C++ TalkerNode implementation
│   ├── talker_node_main.cpp                    # C++ TalkerNode entry point
│   ├── listener_node.cpp                       # C++ ListenerNode implementation
│   └── listener_node_main.cpp                  # C++ ListenerNode entry point
├── ros2_learning_nodes/
│   ├── __init__.py                             # Python module marker
│   ├── hello_node.py                           # Python HelloNode implementation
│   └── companion_node.py                       # Python CompanionNode implementation
├── solutions/
│   ├── README.md                               # Solutions explanation
│   ├── second_node.py                          # Python challenge solution
│   └── second_node_cpp.cpp                     # C++ challenge solution
└── README.md                                   # This lesson guide
```

---

## ✍️ Step-by-Step File Creation (Source Files First)

Follow the hands-on workflow: create all source files and headers first using `touch`, open with `gedit` (or your preferred editor), paste the complete code, and save. Package metadata (`package.xml` and `CMakeLists.txt`) is configured at the end of this stage.

---

### Step 1: Python Module Init (`ros2_learning_nodes/__init__.py`)
- **Terminal:**
  ```bash
  mkdir -p ~/ros2_basics_ws/src/ros2_learning_nodes/ros2_learning_nodes
  cd ~/ros2_basics_ws/src/ros2_learning_nodes/ros2_learning_nodes
  touch __init__.py
  ```

---

### Step 2: Python Hello Node (`ros2_learning_nodes/hello_node.py`)
- **Purpose:** Demonstrates `Node` creation, custom logger output, 1 Hz timer heartbeat, and clean shutdown handling.
- **Terminal:**
  ```bash
  cd ~/ros2_basics_ws/src/ros2_learning_nodes/ros2_learning_nodes
  touch hello_node.py
  chmod +x hello_node.py
  gedit hello_node.py &
  ```
- **File Content:**
  ```python
  #!/usr/bin/env python3
  """
  Lesson 01: Hello World ROS 2 Node (Python).
  Author: Rahul Ramasamy
  """

  import rclpy
  from rclpy.executors import ExternalShutdownException
  from rclpy.node import Node


  class HelloNode(Node):
      def __init__(self):
          super().__init__('hello_node')
          self.counter = 0
          self.timer = self.create_timer(1.0, self.timer_callback)
          self.get_logger().info('HelloNode has started! Emitting heartbeats at 1 Hz.')

      def timer_callback(self):
          self.counter += 1
          self.get_logger().info(f'Hello, ROS 2! Heartbeat count: {self.counter}')


  def main(args=None):
      rclpy.init(args=args)
      node = HelloNode()
      try:
          rclpy.spin(node)
      except (KeyboardInterrupt, ExternalShutdownException):
          pass
      finally:
          try:
              node.destroy_node()
          except Exception:
              pass
          if rclpy.ok():
              rclpy.shutdown()


  if __name__ == '__main__':
      main()
  ```

---

### Step 3: Python Companion Node (`ros2_learning_nodes/companion_node.py`)
- **Purpose:** Demonstrates a second concurrent node running at 2 Hz.
- **Terminal:**
  ```bash
  cd ~/ros2_basics_ws/src/ros2_learning_nodes/ros2_learning_nodes
  touch companion_node.py
  chmod +x companion_node.py
  gedit companion_node.py &
  ```
- **File Content:**
  ```python
  #!/usr/bin/env python3
  """
  Lesson 01: Companion Sensor Monitor Node (Python).
  Author: Rahul Ramasamy
  """

  import rclpy
  from rclpy.executors import ExternalShutdownException
  from rclpy.node import Node


  class CompanionNode(Node):
      def __init__(self):
          super().__init__('companion_node')
          self.ticks = 0
          self.timer = self.create_timer(0.5, self.timer_callback)
          self.get_logger().info('CompanionNode initialized. Monitoring system at 2 Hz.')

      def timer_callback(self):
          self.ticks += 1
          self.get_logger().info(f'Companion heartbeat tick: {self.ticks}')


  def main(args=None):
      rclpy.init(args=args)
      node = CompanionNode()
      try:
          rclpy.spin(node)
      except (KeyboardInterrupt, ExternalShutdownException):
          pass
      finally:
          try:
              node.destroy_node()
          except Exception:
              pass
          if rclpy.ok():
              rclpy.shutdown()


  if __name__ == '__main__':
      main()
  ```

---

### Step 4: C++ Hello Node Header (`include/ros2_learning_nodes/hello_node.hpp`)
- **Terminal:**
  ```bash
  mkdir -p ~/ros2_basics_ws/src/ros2_learning_nodes/include/ros2_learning_nodes
  cd ~/ros2_basics_ws/src/ros2_learning_nodes/include/ros2_learning_nodes
  touch hello_node.hpp
  gedit hello_node.hpp &
  ```
- **File Content:**
  ```cpp
  #pragma once

  #include <chrono>
  #include <memory>
  #include <string>
  #include "rclcpp/rclcpp.hpp"

  namespace ros2_learning_nodes
  {

  class HelloNode : public rclcpp::Node
  {
  public:
    explicit HelloNode(const std::string & node_name = "hello_node_cpp");
    virtual ~HelloNode() = default;

  private:
    void timer_callback();

    rclcpp::TimerBase::SharedPtr timer_;
    size_t count_;
  };

  }  // namespace ros2_learning_nodes
  ```

---

### Step 5: C++ Hello Node Implementation (`src/hello_node.cpp`)
- **Terminal:**
  ```bash
  mkdir -p ~/ros2_basics_ws/src/ros2_learning_nodes/src
  cd ~/ros2_basics_ws/src/ros2_learning_nodes/src
  touch hello_node.cpp
  gedit hello_node.cpp &
  ```
- **File Content:**
  ```cpp
  #include "ros2_learning_nodes/hello_node.hpp"

  using namespace std::chrono_literals;

  namespace ros2_learning_nodes
  {

  HelloNode::HelloNode(const std::string & node_name)
  : Node(node_name), count_(0)
  {
    RCLCPP_INFO(this->get_logger(), "%s has started! Emitting C++ heartbeats at 1 Hz.", node_name.c_str());

    timer_ = this->create_wall_timer(
      1000ms,
      std::bind(&HelloNode::timer_callback, this));
  }

  void HelloNode::timer_callback()
  {
    count_++;
    RCLCPP_INFO(this->get_logger(), "Hello from C++ rclcpp! Heartbeat count: %zu", count_);
  }

  }  // namespace ros2_learning_nodes
  ```

---

### Step 6: C++ Hello Node Entry Point (`src/hello_node_main.cpp`)
- **Terminal:**
  ```bash
  cd ~/ros2_basics_ws/src/ros2_learning_nodes/src
  touch hello_node_main.cpp
  gedit hello_node_main.cpp &
  ```
- **File Content:**
  ```cpp
  #include <memory>
  #include "rclcpp/rclcpp.hpp"
  #include "ros2_learning_nodes/hello_node.hpp"

  int main(int argc, char * argv[])
  {
    rclcpp::init(argc, argv);
    auto node = std::make_shared<ros2_learning_nodes::HelloNode>();
    rclcpp::spin(node);
    rclcpp::shutdown();
    return 0;
  }
  ```

---

### Step 7: Package Manifest (`package.xml`)
- **Terminal:**
  ```bash
  cd ~/ros2_basics_ws/src/ros2_learning_nodes
  touch package.xml
  gedit package.xml &
  ```
- **File Content:**
  ```xml
  <?xml version="1.0"?>
  <?xml-model href="http://download.ros.org/schema/package_format3.xsd" schematypens="http://www.w3.org/2001/XMLSchema"?>
  <package format="3">
    <name>ros2_learning_nodes</name>
    <version>1.0.0</version>
    <description>Lesson 01: ROS 2 Basics, Nodes, and Graph Inspection (Python &amp; C++)</description>
    <maintainer email="rahul.r.joshua123@gmail.com">Rahul Ramasamy</maintainer>
    <author email="rahul.r.joshua123@gmail.com">Rahul Ramasamy</author>
    <license>MIT</license>

    <buildtool_depend>ament_cmake</buildtool_depend>
    <buildtool_depend>ament_cmake_python</buildtool_depend>

    <depend>rclcpp</depend>
    <depend>rclpy</depend>
    <depend>std_msgs</depend>

    <export>
      <build_type>ament_cmake</build_type>
    </export>
  </package>
  ```

---

### Step 8: CMake Build Configuration (`CMakeLists.txt`)
- **Terminal:**
  ```bash
  cd ~/ros2_basics_ws/src/ros2_learning_nodes
  touch CMakeLists.txt
  gedit CMakeLists.txt &
  ```
- **File Content:**
  ```cmake
  cmake_minimum_required(VERSION 3.8)
  project(ros2_learning_nodes)

  if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    add_compile_options(-Wall -Wextra -Wpedantic)
  endif()

  find_package(ament_cmake REQUIRED)
  find_package(ament_cmake_python REQUIRED)
  find_package(rclcpp REQUIRED)
  find_package(rclpy REQUIRED)
  find_package(std_msgs REQUIRED)

  include_directories(include)

  # C++ Shared Library
  add_library(nodes_lib
    src/hello_node.cpp
  )
  ament_target_dependencies(nodes_lib rclcpp std_msgs)

  # C++ Executables
  add_executable(hello_node_cpp src/hello_node_main.cpp)
  target_link_libraries(hello_node_cpp nodes_lib)
  ament_target_dependencies(hello_node_cpp rclcpp std_msgs)

  add_executable(companion_node_cpp src/companion_node.cpp)
  ament_target_dependencies(companion_node_cpp rclcpp std_msgs)

  install(TARGETS
    nodes_lib
    hello_node_cpp
    companion_node_cpp
    DESTINATION lib/${PROJECT_NAME}
  )

  install(DIRECTORY include/
    DESTINATION include
  )

  # Python Package installation
  ament_python_install_package(${PROJECT_NAME})

  # Python Executables
  install(PROGRAMS
    ros2_learning_nodes/hello_node.py
    DESTINATION lib/${PROJECT_NAME}
    RENAME hello_node
  )
  install(PROGRAMS
    ros2_learning_nodes/hello_node.py
    DESTINATION lib/${PROJECT_NAME}
    RENAME hello_node_py
  )
  install(PROGRAMS
    ros2_learning_nodes/companion_node.py
    DESTINATION lib/${PROJECT_NAME}
    RENAME companion_node
  )
  install(PROGRAMS
    ros2_learning_nodes/companion_node.py
    DESTINATION lib/${PROJECT_NAME}
    RENAME companion_node_py
  )
  # Optional / Challenge Solutions (built automatically if solutions/ files are present)
  if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/solutions/second_node.py")
    install(PROGRAMS
      solutions/second_node.py
      DESTINATION lib/${PROJECT_NAME}
      RENAME second_node
    )
    install(PROGRAMS
      solutions/second_node.py
      DESTINATION lib/${PROJECT_NAME}
      RENAME second_node_py
    )
  endif()

  if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/solutions/second_node_cpp.cpp")
    add_executable(second_node_cpp solutions/second_node_cpp.cpp)
    ament_target_dependencies(second_node_cpp rclcpp std_msgs)
    install(TARGETS second_node_cpp DESTINATION lib/${PROJECT_NAME})
  endif()

  ament_package()
  ```

---

## 🔨 Workspace Build & Sourcing

Build the unified package using `colcon`:

```bash
cd ~/ros2_basics_ws
source /opt/ros/humble/setup.bash
colcon build --symlink-install --packages-select ros2_learning_nodes
source install/setup.bash
```

Verify installed executables:
```bash
ros2 pkg executables ros2_learning_nodes
```
*Expected Output:*
```text
ros2_learning_nodes companion_node
ros2_learning_nodes companion_node_cpp
ros2_learning_nodes companion_node_py
ros2_learning_nodes hello_node
ros2_learning_nodes hello_node_cpp
ros2_learning_nodes hello_node_py
ros2_learning_nodes second_node
ros2_learning_nodes second_node_cpp
ros2_learning_nodes second_node_py
```

---

## ▶️ Running Python and C++ Nodes

Open separate terminal windows or tabs:

### 1. Run the Primary Node (`hello_node`)

#### Option A: Run Primary Python Node (`hello_node` or `hello_node_py`)
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_nodes hello_node
```

#### Option B: Run Primary Python Node via `_py` Alias
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_nodes hello_node_py
```

#### Option C: Run Primary C++ Node (`hello_node_cpp`)
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_nodes hello_node_cpp
```

### 2. Run the Multi-Node Companion (`companion_node`)

#### Option A: Run Companion Node (Python)
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_nodes companion_node
```

#### Option B: Run Companion Node via `_py` Alias
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_nodes companion_node_py
```

#### Option C: Run Companion Node (C++)
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_nodes companion_node_cpp
```

### 3. Run the Challenge Solution Node (`second_node`)

#### Option A: Run Solution Node via `ros2 run` (Python)
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_nodes second_node
```

#### Option B: Run Solution Node via Direct Script Execution (Python)
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
python3 ~/ros2_basics_ws/src/ros2_learning_nodes/solutions/second_node.py
```

#### Option C: Run Solution Node via `_py` Alias
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_nodes second_node_py
```

#### Option D: Run Solution Node (C++)
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_nodes second_node_cpp
```

---

## 🔎 ROS 2 CLI Graph Introspection

With either node running, open another terminal tab:

### 1. List Active Nodes
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 node list
```
*Expected Output:*
```text
/hello_node
/hello_node_cpp
```

### 2. Query Detailed Node Info

#### Query Python Node:
```bash
ros2 node info /hello_node
```

#### Query C++ Node:
```bash
ros2 node info /hello_node_cpp
```
*Output reveals publishers (including `/rosout` and parameter event topics), subscribers, service servers, service clients, and action servers.*

---

## ⚠️ Common Beginner Pitfalls & Troubleshooting

| Symptom | Cause | Solution |
| :--- | :--- | :--- |
| **`Package 'ros2_learning_nodes' not found`** | Overlay environment not sourced | Run `source ~/ros2_basics_ws/install/setup.bash` in the current terminal. |
| **`ros2 run` hangs without output** | Logger output buffered or node blocked | Check stdout level: `ros2 run ros2_learning_nodes hello_node --ros-args --log-level info`. |
| **Name collision warning** | Running two nodes with the exact same name `/hello_node` | Remap the name: `ros2 run ros2_learning_nodes hello_node --ros-args -r __node:=second_node`. |

---

## 💡 Practice Questions

Before viewing the full reference solutions below, attempt to solve these practice exercises independently:

### Question 1: Creating an Independent Second Node (Sensor Monitor)
How would you implement a standalone node called `sensor_monitor_node` that publishes status logs at $2\text{ Hz}$ ($0.5\text{ s}$ interval) in both Python and C++?

### Question 2: Parallel Node Execution & Name Collision Behavior
What happens if you run two instances of `hello_node` simultaneously in different terminals without arguments? How do you resolve the duplicate name using command-line remapping?

---

## 🧩 Questions and Solutions

### Question 1: Creating an Independent Second Node (Sensor Monitor)
**Task:** Build a second standalone node running at 2 Hz without interfering with `hello_node`.

### Solution 1: Sensor Monitor Node Implementation

#### Python Implementation (`solutions/second_node.py`):
```python
#!/usr/bin/env python3
"""
Solution to Lesson 01 Challenge: Second Node in Python.
Author: Rahul Ramasamy
"""

import rclpy
from rclpy.node import Node


class SensorMonitorNode(Node):
    def __init__(self):
        super().__init__('sensor_monitor_node')
        self.tick = 0
        self.timer = self.create_timer(0.5, self.timer_callback)
        self.get_logger().info('Sensor Monitor Node started at 2.0 Hz')

    def timer_callback(self):
        self.tick += 1
        self.get_logger().info(f'Monitoring sensors... Tick: {self.tick}')


def main(args=None):
    rclpy.init(args=args)
    node = SensorMonitorNode()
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

#### C++ Implementation (`solutions/second_node_cpp.cpp`):
```cpp
#include <chrono>
#include <memory>
#include "rclcpp/rclcpp.hpp"

using namespace std::chrono_literals;

class SensorMonitorNode : public rclcpp::Node
{
public:
  SensorMonitorNode()
  : Node("sensor_monitor_node_cpp"), tick_(0)
  {
    RCLCPP_INFO(this->get_logger(), "Sensor Monitor Node (C++) started at 2.0 Hz");
    timer_ = this->create_wall_timer(500ms, std::bind(&SensorMonitorNode::timer_callback, this));
  }

private:
  void timer_callback()
  {
    tick_++;
    RCLCPP_INFO(this->get_logger(), "Monitoring sensors (C++)... Tick: %zu", tick_);
  }

  rclcpp::TimerBase::SharedPtr timer_;
  size_t tick_;
};

int main(int argc, char * argv[])
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<SensorMonitorNode>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
```

---

### Question 2: Parallel Node Execution & Name Collision Behavior
**Task:** Resolve ROS 2 node name collisions via CLI remapping.

### Solution 2: Concurrent Graph Introspection & Remapping

In ROS 2, running two nodes with identical fully qualified names creates duplicate node collisions on the DDS graph. To run multiple instances cleanly:

#### Terminal 1: Run default hello_node
```bash
ros2 run ros2_learning_nodes hello_node
```

#### Terminal 2: Run second instance remapped to a unique node name
```bash
ros2 run ros2_learning_nodes hello_node --ros-args -r __node:=hello_node_instance_2
```

#### Terminal 3: Verify both distinct nodes exist on the graph
```bash
ros2 node list
```

---

## 🔄 Curriculum Flow: Transition to Lesson 02

```mermaid
flowchart LR
    L1["Lesson 01: Basics & Nodes\n(Process Execution & Timers)"] -->|Asynchronous Streaming| L2["Lesson 02: Topics\n(Publishers & Subscribers)"]
```

> **Why Topics?** Isolated nodes cannot achieve robotics objectives alone. To steer a robot or stream sensor readings, nodes must communicate.
>
> In **Lesson 02**, you will learn **ROS 2 Topics**—enabling asynchronous, multi-publisher, multi-subscriber data streaming in both Python and C++!

- ➡️ **Next Lesson:** [Lesson 02: Topics & Velocity Control](../ros2_learning_topics/README.md)
