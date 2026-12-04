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
│   ├── companion_node.cpp                      # C++ CompanionNode implementation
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

### Step 0: Prepare a Clean Workspace (If Rebuilding Lessons 01–10 From Scratch After `git clone`)

> [!IMPORTANT]
> **Why Back Up `src/` Before Creating Lessons 01–10 Yourself?**
>
> If you cloned this repository, `~/ros2_basics_ws/src/` already contains all 10 finished lesson packages (`ros2_learning_nodes` through `ros2_learning_capstone`).
>
> - **Want to just run the existing code?** Skip Step 0 and use `bash scripts/build_all.sh`!
> - **Want to type and build Lessons 01–10 yourself from scratch?** Move the reference `src/` folder aside into `src_backup/` and add `COLCON_IGNORE` so `colcon build` does **not** see duplicate packages:

```bash
cd ~/ros2_basics_ws
bash scripts/clean_build.sh
mv ~/ros2_basics_ws/src ~/ros2_basics_ws/src_backup
touch ~/ros2_basics_ws/src_backup/COLCON_IGNORE
mkdir -p ~/ros2_basics_ws/src
cd ~/ros2_basics_ws/src
```
*What each line does:*
1. `bash scripts/clean_build.sh` — Deletes pre-built `build/`, `install/`, and `log/` files so old nodes don't stay active.
2. `mv .../src .../src_backup` — Saves all 10 finished reference packages safely in `src_backup/`.
3. `touch .../src_backup/COLCON_IGNORE` — Tells `colcon` to ignore `src_backup/` so it won't cause duplicate-package errors when you create your own packages in `src/`.
4. `mkdir -p ~/ros2_basics_ws/src` — Gives you a clean, empty `src/` folder ready for Lessons 01–10.

> [!TIP]
> **After Running Step 0**
>
> - **Open a fresh terminal** (or run `source /opt/ros/humble/setup.bash` in a clean shell) so the old `install/setup.bash` is not still sourced before building your own Lesson 01 package.
> - **When you reach Lesson 04 (`ros2_learning_actions`):** Lesson 04 uses custom action definitions from Lesson 08 (`ros2_learning_interfaces`). Copy it temporarily from your backup (`cp -r ~/ros2_basics_ws/src_backup/ros2_learning_interfaces ~/ros2_basics_ws/src/`), or complete Lesson 08 first.
> - **Always stop one lesson (`Ctrl+C`)** before launching the next so nodes/topics/TF frames do not collide at runtime (or isolate terminals with separate `export ROS_DOMAIN_ID=<n>` values).

---

### Step 1: Package Directories & Python Module Init (`ros2_learning_nodes/__init__.py`)
- **Terminal:**
  ```bash
  mkdir -p ~/ros2_basics_ws/src/ros2_learning_nodes/include/ros2_learning_nodes
  mkdir -p ~/ros2_basics_ws/src/ros2_learning_nodes/src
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
  Lesson 01: Hello Node
  Author: Rahul Ramasamy
  Email: rahul.r.joshua123@gmail.com
  GitHub: https://github.com/rahul-r-joshua
  Portfolio: https://rahul-r-joshua.github.io/portfolio/
  Demonstrates fundamental rclpy node creation, periodic timers (heartbeats),
  and clean context shutdown.
  """

  import rclpy
  from rclpy.executors import ExternalShutdownException
  from rclpy.node import Node


  class HelloNode(Node):
      """A minimal, robust beginner node that logs a greeting and periodic heartbeat."""

      def __init__(self, node_name: str = 'hello_node', timer_period: float = 1.0):
          super().__init__(node_name)
          self.counter = 0
          self.timer_period = timer_period

          # Display personalized beginner-friendly greeting
          self.get_logger().info("Hello Rahul! Welcome to ROS 2 Robotics Learning Lab.")
          self.get_logger().info(f"Heartbeat interval set to {self.timer_period} second(s).")

          # Periodic timer (heartbeat)
          self.timer = self.create_timer(self.timer_period, self._timer_callback)

      def _timer_callback(self):
          """Periodic callback invoked by the ROS 2 executor."""
          self.counter += 1
          self.get_logger().info(
              f"Heartbeat #{self.counter} - ROS 2 is running smoothly."
          )


  def main(args=None):
      # Initialize the ROS 2 Python client library
      rclpy.init(args=args)

      node = HelloNode()

      try:
          # Keep the node running and processing callbacks until interrupted
          rclpy.spin(node)
      except (KeyboardInterrupt, ExternalShutdownException):
          # Normal, expected user termination via Ctrl+C or SIGINT/SIGTERM
          pass
      finally:
          # Clean destruction order:
          # 1. Destroy node first to release timers and executors
          node.destroy_node()
          # 2. Check if rclpy is active before shutting down context to avoid duplicate calls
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
  Lesson 01: Companion Node
  Demonstrates running multiple independent nodes in parallel with unique names.

  Author: Rahul Ramasamy
  Email: rahul.r.joshua123@gmail.com
  GitHub: https://github.com/rahul-r-joshua
  Portfolio: https://rahul-r-joshua.github.io/portfolio/
  """

  import rclpy
  from rclpy.executors import ExternalShutdownException
  from rclpy.node import Node


  class CompanionNode(Node):
      def __init__(self):
          super().__init__('companion_node')
          self.count = 0
          self.get_logger().info(f"Hello from companion node '{self.get_name()}'!")
          self.timer = self.create_timer(2.0, self._tick)

      def _tick(self):
          self.count += 1
          self.get_logger().info(f"[{self.get_name()}] Companion tick #{self.count}")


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
  /**
   * Author: Rahul Ramasamy
   * Email: rahul.r.joshua123@gmail.com
   * GitHub: https://github.com/rahul-r-joshua
   * Portfolio: https://rahul-r-joshua.github.io/portfolio/
   */

  #ifndef ROS2_LEARNING_NODES_CPP__HELLO_NODE_HPP_
  #define ROS2_LEARNING_NODES_CPP__HELLO_NODE_HPP_

  #include <chrono>
  #include <memory>
  #include <string>
  #include "rclcpp/rclcpp.hpp"

  namespace ros2_learning_nodes
  {

  /**
   * @brief A beginner-friendly C++ ROS 2 node demonstrating class inheritance from
   *        rclcpp::Node, periodic timer callbacks (heartbeat), and logging.
   */
  class HelloNode : public rclcpp::Node
  {
  public:
    explicit HelloNode(
      const std::string & node_name = "hello_node_cpp",
      const std::chrono::milliseconds & timer_period = std::chrono::milliseconds(1000));

    virtual ~HelloNode() = default;

  private:
    void timer_callback();

    rclcpp::TimerBase::SharedPtr timer_;
    size_t counter_;
    std::chrono::milliseconds timer_period_;
  };

  }  // namespace ros2_learning_nodes

  #endif  // ROS2_LEARNING_NODES_CPP__HELLO_NODE_HPP_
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
  /**
   * Lesson 01: Hello Node (C++ Implementation)
   * Author: Rahul Ramasamy
   * Email: rahul.r.joshua123@gmail.com
   * GitHub: https://github.com/rahul-r-joshua
   * Portfolio: https://rahul-r-joshua.github.io/portfolio/
   *
   * Demonstrates fundamental rclcpp node creation, periodic timers (heartbeats),
   * and clean context shutdown.
   */

  #include "ros2_learning_nodes/hello_node.hpp"
  #include <chrono>
  #include <memory>

  using namespace std::chrono_literals;

  namespace ros2_learning_nodes
  {

  HelloNode::HelloNode(
    const std::string & node_name,
    const std::chrono::milliseconds & timer_period)
  : Node(node_name), counter_(0), timer_period_(timer_period)
  {
    // Display personalized beginner-friendly greeting
    RCLCPP_INFO(this->get_logger(), "Hello Rahul! Welcome to ROS 2 Robotics Learning Lab (C++).");
    RCLCPP_INFO(
      this->get_logger(),
      "Heartbeat interval set to %ld ms.",
      timer_period_.count());

    // Periodic heartbeat timer
    timer_ = this->create_wall_timer(
      timer_period_,
      std::bind(&HelloNode::timer_callback, this));
  }

  void HelloNode::timer_callback()
  {
    counter_++;
    RCLCPP_INFO(
      this->get_logger(),
      "Heartbeat #%zu - ROS 2 is running smoothly.",
      counter_);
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
  /**
   * Main entry point for hello_node_cpp
   * Author: Rahul Ramasamy
   * Email: rahul.r.joshua123@gmail.com
   * GitHub: https://github.com/rahul-r-joshua
   * Portfolio: https://rahul-r-joshua.github.io/portfolio/
   */

  #include <memory>
  #include "rclcpp/rclcpp.hpp"
  #include "ros2_learning_nodes/hello_node.hpp"

  int main(int argc, char ** argv)
  {
    // Initialize the ROS 2 C++ client library
    rclcpp::init(argc, argv);

    auto node = std::make_shared<ros2_learning_nodes::HelloNode>();

    RCLCPP_INFO(node->get_logger(), "Spinning C++ hello_node... Press Ctrl+C to stop.");

    try {
      // Keep node running and dispatching timer callbacks
      rclcpp::spin(node);
    } catch (const std::exception & e) {
      RCLCPP_ERROR(node->get_logger(), "Exception caught in spin: %s", e.what());
    }

    // Clean shutdown handling
    RCLCPP_INFO(node->get_logger(), "Shutting down C++ node cleanly.");
    rclcpp::shutdown();
    return 0;
  }
  ```

---

### Step 6b: C++ Companion Node (`src/companion_node.cpp`)
- **Terminal:**
  ```bash
  cd ~/ros2_basics_ws/src/ros2_learning_nodes/src
  touch companion_node.cpp
  gedit companion_node.cpp &
  ```
- **File Content:**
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
  #include <string>
  #include "rclcpp/rclcpp.hpp"

  using namespace std::chrono_literals;

  namespace ros2_learning_nodes
  {

  class CompanionNode : public rclcpp::Node
  {
  public:
    explicit CompanionNode(const std::string & node_name = "companion_node_cpp")
    : Node(node_name), count_(0)
    {
      RCLCPP_INFO(this->get_logger(), "Hello from companion node '%s'!", this->get_name());
      timer_ = this->create_wall_timer(
        2000ms,
        std::bind(&CompanionNode::tick_callback, this));
    }

  private:
    void tick_callback()
    {
      count_++;
      RCLCPP_INFO(this->get_logger(), "[%s] Companion tick #%zu", this->get_name(), count_);
    }

    rclcpp::TimerBase::SharedPtr timer_;
    size_t count_;
  };

  }  // namespace ros2_learning_nodes

  int main(int argc, char ** argv)
  {
    rclcpp::init(argc, argv);
    auto node = std::make_shared<ros2_learning_nodes::CompanionNode>();
    try {
      rclcpp::spin(node);
    } catch (const std::exception & e) {
      RCLCPP_ERROR(node->get_logger(), "Exception caught: %s", e.what());
    }
    rclcpp::shutdown();
    return 0;
  }
  ```

---

### Step 6c: Bonus C++ String Talker & Listener (`talker_node` & `listener_node`)

#### 1. `include/ros2_learning_nodes/talker_node.hpp`
```bash
cd ~/ros2_basics_ws/src/ros2_learning_nodes/include/ros2_learning_nodes
touch talker_node.hpp
gedit talker_node.hpp &
```
```cpp
/**
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#ifndef ROS2_LEARNING_NODES_CPP__TALKER_NODE_HPP_
#define ROS2_LEARNING_NODES_CPP__TALKER_NODE_HPP_

#include <chrono>
#include <memory>
#include <string>
#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/string.hpp"

namespace ros2_learning_nodes
{

/**
 * @brief A beginner-friendly C++ publisher node demonstrating topic publishers
 *        with standard string messages.
 */
class TalkerNode : public rclcpp::Node
{
public:
  explicit TalkerNode(const std::string & node_name = "talker_node_cpp");
  virtual ~TalkerNode() = default;

private:
  void timer_callback();

  rclcpp::Publisher<std_msgs::msg::String>::SharedPtr publisher_;
  rclcpp::TimerBase::SharedPtr timer_;
  size_t count_;
};

}  // namespace ros2_learning_nodes

#endif  // ROS2_LEARNING_NODES_CPP__TALKER_NODE_HPP_
```

#### 2. `src/talker_node.cpp` & `src/talker_node_main.cpp`
```bash
cd ~/ros2_basics_ws/src/ros2_learning_nodes/src
touch talker_node.cpp talker_node_main.cpp
gedit talker_node.cpp talker_node_main.cpp &
```
`src/talker_node.cpp`:
```cpp
/**
 * Lesson 02: Simple Publisher (C++ Implementation)
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#include "ros2_learning_nodes/talker_node.hpp"
#include <chrono>
#include <memory>

using namespace std::chrono_literals;

namespace ros2_learning_nodes
{

TalkerNode::TalkerNode(const std::string & node_name)
: Node(node_name), count_(0)
{
  publisher_ = this->create_publisher<std_msgs::msg::String>("/chatter_cpp", 10);
  timer_ = this->create_wall_timer(
    1000ms,
    std::bind(&TalkerNode::timer_callback, this));
  RCLCPP_INFO(this->get_logger(), "TalkerNode initialized. Publishing to /chatter_cpp at 1 Hz.");
}

void TalkerNode::timer_callback()
{
  auto message = std_msgs::msg::String();
  message.data = "Hello from ROS 2 C++ Publisher! Count: " + std::to_string(count_++);
  RCLCPP_INFO(this->get_logger(), "Publishing: '%s'", message.data.c_str());
  publisher_->publish(message);
}

}  // namespace ros2_learning_nodes
```
`src/talker_node_main.cpp`:
```cpp
/**
 * Main entry point for talker_node_cpp
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#include <memory>
#include "rclcpp/rclcpp.hpp"
#include "ros2_learning_nodes/talker_node.hpp"

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<ros2_learning_nodes::TalkerNode>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
```

#### 3. `include/ros2_learning_nodes/listener_node.hpp`, `src/listener_node.cpp`, & `src/listener_node_main.cpp`
```bash
cd ~/ros2_basics_ws/src/ros2_learning_nodes
touch include/ros2_learning_nodes/listener_node.hpp src/listener_node.cpp src/listener_node_main.cpp
gedit include/ros2_learning_nodes/listener_node.hpp src/listener_node.cpp src/listener_node_main.cpp &
```
`include/ros2_learning_nodes/listener_node.hpp`:
```cpp
/**
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#ifndef ROS2_LEARNING_NODES_CPP__LISTENER_NODE_HPP_
#define ROS2_LEARNING_NODES_CPP__LISTENER_NODE_HPP_

#include <memory>
#include <string>
#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/string.hpp"

namespace ros2_learning_nodes
{

/**
 * @brief A beginner-friendly C++ subscriber node demonstrating topic subscriptions
 *        with standard string messages.
 */
class ListenerNode : public rclcpp::Node
{
public:
  explicit ListenerNode(const std::string & node_name = "listener_node_cpp");
  virtual ~ListenerNode() = default;

private:
  void topic_callback(const std_msgs::msg::String::SharedPtr msg);

  rclcpp::Subscription<std_msgs::msg::String>::SharedPtr subscription_;
};

}  // namespace ros2_learning_nodes

#endif  // ROS2_LEARNING_NODES_CPP__LISTENER_NODE_HPP_
```
`src/listener_node.cpp`:
```cpp
/**
 * Lesson 02: Simple Subscriber (C++ Implementation)
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#include "ros2_learning_nodes/listener_node.hpp"
#include <memory>

namespace ros2_learning_nodes
{

ListenerNode::ListenerNode(const std::string & node_name)
: Node(node_name)
{
  subscription_ = this->create_subscription<std_msgs::msg::String>(
    "/chatter_cpp", 10,
    std::bind(&ListenerNode::topic_callback, this, std::placeholders::_1));
  RCLCPP_INFO(this->get_logger(), "ListenerNode initialized. Subscribed to /chatter_cpp.");
}

void ListenerNode::topic_callback(const std_msgs::msg::String::SharedPtr msg)
{
  RCLCPP_INFO(this->get_logger(), "Received message: '%s'", msg->data.c_str());
}

}  // namespace ros2_learning_nodes
```
`src/listener_node_main.cpp`:
```cpp
/**
 * Main entry point for listener_node_cpp
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#include <memory>
#include "rclcpp/rclcpp.hpp"
#include "ros2_learning_nodes/listener_node.hpp"

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<ros2_learning_nodes::ListenerNode>();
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
  <!--
    Author: Rahul Ramasamy
    Email: rahul.r.joshua123@gmail.com
    GitHub: https://github.com/rahul-r-joshua
    Portfolio: https://rahul-r-joshua.github.io/portfolio/
  -->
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
  # Author: Rahul Ramasamy
  # Email: rahul.r.joshua123@gmail.com
  # GitHub: https://github.com/rahul-r-joshua
  # Portfolio: https://rahul-r-joshua.github.io/portfolio/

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

  # C++ Library
  add_library(nodes_lib
    src/hello_node.cpp
  )
  ament_target_dependencies(nodes_lib rclcpp)

  # C++ Executables
  add_executable(hello_node_cpp src/hello_node_main.cpp)
  target_link_libraries(hello_node_cpp nodes_lib)
  ament_target_dependencies(hello_node_cpp rclcpp)

  add_executable(companion_node_cpp src/companion_node.cpp)
  ament_target_dependencies(companion_node_cpp rclcpp)

  add_executable(talker_node_cpp src/talker_node.cpp src/talker_node_main.cpp)
  ament_target_dependencies(talker_node_cpp rclcpp std_msgs)

  add_executable(listener_node_cpp src/listener_node.cpp src/listener_node_main.cpp)
  ament_target_dependencies(listener_node_cpp rclcpp std_msgs)

  install(TARGETS
    nodes_lib
    hello_node_cpp
    companion_node_cpp
    talker_node_cpp
    listener_node_cpp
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
    ament_target_dependencies(second_node_cpp rclcpp)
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
*What this checks:* Lists every runnable ROS 2 program inside the `ros2_learning_nodes` package so you can confirm the build worked.

*Expected Output:*
```text
ros2_learning_nodes companion_node
ros2_learning_nodes companion_node_cpp
ros2_learning_nodes companion_node_py
ros2_learning_nodes hello_node
ros2_learning_nodes hello_node_cpp
ros2_learning_nodes hello_node_py
ros2_learning_nodes listener_node_cpp
ros2_learning_nodes second_node
ros2_learning_nodes second_node_cpp
ros2_learning_nodes second_node_py
ros2_learning_nodes talker_node_cpp
```
*What the output means:* Each line shows `<package_name> <executable_name>`. Seeing all 11 names here means both your Python scripts and compiled C++ programs are ready to run.

---

## ▶️ Running Python and C++ Nodes

Open separate terminal windows or tabs:

> [!TIP]
> **Why `_py` Aliases Exist & What Can Run Together**
>
> - `hello_node` (Option A) and `hello_node_py` (Option B) launch the **same** Python script and register `/hello_node` — run only one of them at a time (same for `companion_node` vs. `companion_node_py`).
> - `hello_node_cpp` registers `/hello_node_cpp`, so you **can** run Python and C++ nodes at the same time in separate terminals without name collisions.

### 1. Run the Primary Node (`hello_node`)

#### Option A: Run Primary Python Node (`hello_node` or `hello_node_py`)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_nodes hello_node
```
*What this runs:* Starts the Python `hello_node`, which prints a welcome greeting and then ticks once every second until you stop it with `Ctrl+C`.

*Expected Output:*
```text
[INFO] [<timestamp>] [hello_node]: Hello Rahul! Welcome to ROS 2 Robotics Learning Lab.
[INFO] [<timestamp>] [hello_node]: Heartbeat interval set to 1.0 second(s).
[INFO] [<timestamp>] [hello_node]: Heartbeat #1 - ROS 2 is running smoothly.
[INFO] [<timestamp>] [hello_node]: Heartbeat #2 - ROS 2 is running smoothly.
```
*What the output means:* `[INFO]` means it is a normal status message, `[hello_node]` is the node's name, and the heartbeat counter goes up by 1 every second—like a pulse showing the node is alive.

#### Option B: Run Primary Python Node via `_py` Alias
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_nodes hello_node_py
```
*What this runs:* Launches the exact same Python node as Option A, using its `_py` alias name so it is easy to tell apart from the `_cpp` version.

*Expected Output:*
```text
[INFO] [<timestamp>] [hello_node]: Hello Rahul! Welcome to ROS 2 Robotics Learning Lab.
[INFO] [<timestamp>] [hello_node]: Heartbeat interval set to 1.0 second(s).
[INFO] [<timestamp>] [hello_node]: Heartbeat #1 - ROS 2 is running smoothly.
[INFO] [<timestamp>] [hello_node]: Heartbeat #2 - ROS 2 is running smoothly.
```
*What the output means:* Even though you typed `hello_node_py`, the node still registers itself as `[hello_node]` and ticks every second (press `Ctrl+C` to stop it).

#### Option C: Run Primary C++ Node (`hello_node_cpp`)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_nodes hello_node_cpp
```
*What this runs:* Starts the compiled C++ version of `hello_node`, which logs a greeting and prints a heartbeat every 1000 ms (1 second).

*Expected Output:*
```text
[INFO] [<timestamp>] [hello_node_cpp]: Hello Rahul! Welcome to ROS 2 Robotics Learning Lab (C++).
[INFO] [<timestamp>] [hello_node_cpp]: Heartbeat interval set to 1000 ms.
[INFO] [<timestamp>] [hello_node_cpp]: Spinning C++ hello_node... Press Ctrl+C to stop.
[INFO] [<timestamp>] [hello_node_cpp]: Heartbeat #1 - ROS 2 is running smoothly.
[INFO] [<timestamp>] [hello_node_cpp]: Heartbeat #2 - ROS 2 is running smoothly.
```
*What the output means:* The node name `[hello_node_cpp]` is different from Python's `[hello_node]`, so both can run at the same time in separate terminals without bumping into each other.

### 2. Run the Multi-Node Companion (`companion_node`)

#### Option A: Run Companion Node (Python)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_nodes companion_node
```
*What this runs:* Starts a second Python node (`companion_node`) that prints a greeting and logs a tick every 2 seconds.

*Expected Output:*
```text
[INFO] [<timestamp>] [companion_node]: Hello from companion node 'companion_node'!
[INFO] [<timestamp>] [companion_node]: [companion_node] Companion tick #1
[INFO] [<timestamp>] [companion_node]: [companion_node] Companion tick #2
```
*What the output means:* Because it has its own unique name `[companion_node]`, you can run it alongside `hello_node` to see multiple nodes working at the same time.

#### Option B: Run Companion Node via `_py` Alias
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_nodes companion_node_py
```
*What this runs:* Runs the exact same Python companion node as Option A using the `_py` alias executable name.

*Expected Output:*
```text
[INFO] [<timestamp>] [companion_node]: Hello from companion node 'companion_node'!
[INFO] [<timestamp>] [companion_node]: [companion_node] Companion tick #1
[INFO] [<timestamp>] [companion_node]: [companion_node] Companion tick #2
```
*What the output means:* Just like `hello_node_py`, this launches the Python `companion_node` and prints a tick every 2 seconds until you press `Ctrl+C`.

#### Option C: Run Companion Node (C++)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_nodes companion_node_cpp
```
*What this runs:* Runs the C++ version of the companion node, which logs a greeting and prints a tick every 2 seconds.

*Expected Output:*
```text
[INFO] [<timestamp>] [companion_node_cpp]: Hello from companion node 'companion_node_cpp'!
[INFO] [<timestamp>] [companion_node_cpp]: [companion_node_cpp] Companion tick #1
[INFO] [<timestamp>] [companion_node_cpp]: [companion_node_cpp] Companion tick #2
```
*What the output means:* `[companion_node_cpp]` runs independently alongside the Python nodes, showing that Python and C++ nodes live happily on the same ROS 2 graph.

### 3. Run Bonus C++ String Talker & Listener (`talker_node_cpp` / `listener_node_cpp`)

#### Terminal 1: Start C++ Talker (publishes to `/chatter_cpp`)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_nodes talker_node_cpp
```
*What this runs:* Starts a C++ publisher node that sends a numbered text message onto the `/chatter_cpp` topic once every second.

*Expected Output (Terminal 1):*
```text
[INFO] [<timestamp>] [talker_node_cpp]: TalkerNode initialized. Publishing to /chatter_cpp at 1 Hz.
[INFO] [<timestamp>] [talker_node_cpp]: Publishing: 'Hello from ROS 2 C++ Publisher! Count: 0'
[INFO] [<timestamp>] [talker_node_cpp]: Publishing: 'Hello from ROS 2 C++ Publisher! Count: 1'
```
*What the output means:* Each line confirms that `talker_node_cpp` sent out a new text message with an increasing count (`0`, `1`, `2`, ...).

#### Terminal 2: Start C++ Listener (subscribes to `/chatter_cpp`)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_nodes listener_node_cpp
```
*What this runs:* Starts a C++ subscriber node that listens to `/chatter_cpp` and prints every message sent by `talker_node_cpp`.

*Expected Output (Terminal 2):*
```text
[INFO] [<timestamp>] [listener_node_cpp]: ListenerNode initialized. Subscribed to /chatter_cpp.
[INFO] [<timestamp>] [listener_node_cpp]: Received message: 'Hello from ROS 2 C++ Publisher! Count: 0'
[INFO] [<timestamp>] [listener_node_cpp]: Received message: 'Hello from ROS 2 C++ Publisher! Count: 1'
```
*What the output means:* This proves the two separate programs are talking to each other—every message published in Terminal 1 shows up here in Terminal 2.

---

## 🔎 ROS 2 CLI Graph Introspection

With both `hello_node` and `hello_node_cpp` running, open another terminal tab:

### 1. List Active Nodes
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 node list
```
*What this checks:* Asks ROS 2 to list the names of all nodes currently running on the network.

*Expected Output:*
```text
/hello_node
/hello_node_cpp
```
*What the output means:* Each line with a `/` in front is a live node ROS 2 can see right now. (If you also have `companion_node` or `talker_node_cpp` running, their names will appear here too.)

### 2. Query Detailed Node Info

#### Query Python Node:
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 node info /hello_node
```
*What this checks:* Inspects the Python `/hello_node` to see what topics and services it exposes on the ROS 2 graph.

*Expected Output:*
```text
/hello_node
  Subscribers:

  Publishers:
    /parameter_events: rcl_interfaces/msg/ParameterEvent
    /rosout: rcl_interfaces/msg/Log
  Service Servers:
    /hello_node/describe_parameters: rcl_interfaces/srv/DescribeParameters
    /hello_node/get_parameter_types: rcl_interfaces/srv/GetParameterTypes
    /hello_node/get_parameters: rcl_interfaces/srv/GetParameters
    /hello_node/list_parameters: rcl_interfaces/srv/ListParameters
    /hello_node/set_parameters: rcl_interfaces/srv/SetParameters
    /hello_node/set_parameters_atomically: rcl_interfaces/srv/SetParametersAtomically
  Service Clients:

  Action Servers:

  Action Clients:
```
*What the output means:* Even a simple node automatically creates `/rosout` (for sending log messages) and built-in parameter services (so tools can read or change its settings while it runs).

#### Query C++ Node:
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 node info /hello_node_cpp
```
*What this checks:* Inspects the C++ `/hello_node_cpp` to compare its connections with the Python node.

*Expected Output:*
```text
/hello_node_cpp
  Subscribers:
    /parameter_events: rcl_interfaces/msg/ParameterEvent
  Publishers:
    /parameter_events: rcl_interfaces/msg/ParameterEvent
    /rosout: rcl_interfaces/msg/Log
  Service Servers:
    /hello_node_cpp/describe_parameters: rcl_interfaces/srv/DescribeParameters
    /hello_node_cpp/get_parameter_types: rcl_interfaces/srv/GetParameterTypes
    /hello_node_cpp/get_parameters: rcl_interfaces/srv/GetParameters
    /hello_node_cpp/list_parameters: rcl_interfaces/srv/ListParameters
    /hello_node_cpp/set_parameters: rcl_interfaces/srv/SetParameters
    /hello_node_cpp/set_parameters_atomically: rcl_interfaces/srv/SetParametersAtomically
  Service Clients:

  Action Servers:

  Action Clients:
```
*What the output means:* Like the Python node, `/hello_node_cpp` exposes `/rosout` for logging and parameter services under `/hello_node_cpp/...` (and in `rclcpp`, it also subscribes to `/parameter_events` by default).

---

## ⚠️ Common Beginner Pitfalls & Troubleshooting

| Symptom | Cause | Solution |
| :--- | :--- | :--- |
| **`Package 'ros2_learning_nodes' not found`** | Overlay environment not sourced | Run `source ~/ros2_basics_ws/install/setup.bash` in the current terminal. |
| **`ros2 run` hangs without output** | Logger output buffered or node blocked | Check stdout level: `ros2 run ros2_learning_nodes hello_node --ros-args --log-level info`. |
| **Name collision warning** | Running two nodes with the exact same name `/hello_node` | Remap the name: `ros2 run ros2_learning_nodes hello_node --ros-args -r __node:=second_node`. |

---

## 💡 Practice Questions

Before checking the solutions, attempt these practice exercises independently:

### Question 1: Creating an Independent Second Node (Sensor Monitor)
How would you implement a standalone node called `sensor_monitor_node` that publishes status logs at $2\text{ Hz}$ ($0.5\text{ s}$ interval) in both Python and C++?

### Question 2: Parallel Node Execution & Name Collision Behavior
What happens if you run two instances of `hello_node` simultaneously in different terminals without arguments? How do you resolve the duplicate name using command-line remapping?

> 💡 **Solutions & Run Commands:** See [solutions/README.md](solutions/README.md) for complete Python & C++ solution code, build steps, and verification commands.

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
