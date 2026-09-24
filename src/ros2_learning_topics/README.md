# Lesson 02: ROS 2 Topics, Publishers, and Subscribers (Python & C++)

**Author:** Rahul Ramasamy  
- **GitHub:** [https://github.com/rahul-r-joshua](https://github.com/rahul-r-joshua)  
- **Portfolio:** [https://rahul-r-joshua.github.io/portfolio/](https://rahul-r-joshua.github.io/portfolio/)  
- **LinkedIn:** [https://www.linkedin.com/in/rahul-ramasamy-in/](https://www.linkedin.com/in/rahul-ramasamy-in/)  
- **Email:** rahul.r.joshua123@gmail.com  

<div align="center">
  <img src="../../assets/gifs/lesson02_topics_velocity_hd.gif" alt="Lesson 02 Topics and Velocity Demonstration" width="100%"/>
</div>

---

## 🎯 Learning Objectives

By the end of this lesson, you will be able to:
1. Explain the asynchronous publish-subscribe communication paradigm in ROS 2.
2. Publish `geometry_msgs/msg/Twist` robot velocity commands in both **Python** and **C++**.
3. Subscribe to `/robot/cmd_vel` and process live telemetry in both **Python** and **C++**.
4. Verify cross-language interoperability: Python Publisher $\leftrightarrow$ C++ Subscriber and C++ Publisher $\leftrightarrow$ Python Subscriber.
5. Introspect active topics using the ROS 2 CLI (`ros2 topic list`, `ros2 topic echo`, `ros2 topic hz`, `ros2 topic info`).
6. Configure Quality of Service (QoS) history depth for reliable communication.

---

## 🧠 Concepts

- **Topic:** A named unidirectional communication bus over which nodes exchange messages anonymously.
- **Publisher:** A node component that serializes and transmits strongly typed data onto a topic at a given frequency or event.
- **Subscriber:** A node component that registers a callback to receive and deserialize incoming messages whenever data arrives.
- **Anonymous Decoupling:** Publishers do not know who is subscribing, and subscribers do not know who is publishing. This decouples hardware and software components.
- **Message Type:** All data flowing through topics adheres to strict interface contracts (e.g. `geometry_msgs/msg/Twist`, `std_msgs/msg/String`).

---

## 📁 Package Architecture

```text
ros2_learning_topics/
├── CMakeLists.txt                              # CMake build & install definitions
├── package.xml                                 # Dependencies on rclcpp, rclpy, geometry_msgs, std_msgs
├── include/
│   └── ros2_learning_topics/
│       ├── velocity_publisher.hpp              # Header for Twist velocity publisher
│       ├── velocity_subscriber.hpp             # Header for Twist velocity subscriber
│       ├── simple_publisher.hpp                # Header for String publisher
│       ├── simple_subscriber.hpp               # Header for String subscriber
│       └── cmd_vel_multiplexer.hpp             # Header for multiplexer solution
├── src/
│   ├── velocity_publisher.cpp                  # C++ Twist velocity publisher implementation
│   ├── velocity_subscriber.cpp                 # C++ Twist velocity subscriber implementation
│   ├── simple_publisher.cpp                    # C++ String publisher implementation
│   └── simple_subscriber.cpp                   # C++ String subscriber implementation
├── ros2_learning_topics/
│   ├── __init__.py                             # Python module marker
│   ├── velocity_publisher.py                   # Python Twist velocity publisher
│   ├── velocity_subscriber.py                  # Python Twist velocity subscriber
│   ├── simple_publisher.py                     # Python String publisher
│   └── simple_subscriber.py                    # Python String subscriber
├── solutions/
│   ├── README.md                               # Multiplexer & velocity filter guide
│   ├── cmd_vel_multiplexer.py                  # Python multiplexer solution
│   ├── cmd_vel_multiplexer.cpp                 # C++ multiplexer solution
│   └── velocity_filter_node.py                 # Python velocity threshold filter solution
└── README.md                                   # This lesson guide
```

---

## ✍️ Step-by-Step File Creation (Source Files First)

Follow the hands-on workflow: create all source files in `src/` and `ros2_learning_topics/` first using `touch`, open with `gedit`, paste the code, and save. Package metadata (`package.xml` and `CMakeLists.txt`) is documented at the end of this stage.

---

### Step 1: Python Velocity Publisher (`ros2_learning_topics/velocity_publisher.py`)
- **Purpose:** Publishes sinusoidal linear and angular velocities to `/robot/cmd_vel` at 5 Hz.
- **Terminal:**
  ```bash
  mkdir -p ~/ros2_basics_ws/src/ros2_learning_topics/ros2_learning_topics
  cd ~/ros2_basics_ws/src/ros2_learning_topics/ros2_learning_topics
  touch __init__.py velocity_publisher.py
  chmod +x velocity_publisher.py
  gedit velocity_publisher.py &
  ```
- **File Content:**
  ```python
  #!/usr/bin/env python3
  import math
  import rclpy
  from rclpy.executors import ExternalShutdownException
  from rclpy.node import Node
  from geometry_msgs.msg import Twist


  class VelocityPublisher(Node):
      def __init__(self, topic: str = '/robot/cmd_vel', rate_hz: float = 5.0):
          super().__init__('velocity_publisher')
          self.publisher_ = self.create_publisher(Twist, topic, 10)
          self.step = 0
          self.timer = self.create_timer(1.0 / rate_hz, self._timer_callback)
          self.get_logger().info(f"VelocityPublisher active on '{topic}' at {rate_hz} Hz.")

      def _timer_callback(self):
          cmd = Twist()
          self.step += 1
          cmd.linear.x = 0.5 + 0.2 * math.sin(self.step * 0.1)
          cmd.angular.z = 0.3 * math.cos(self.step * 0.1)
          self.publisher_.publish(cmd)
          self.get_logger().info(
              f"Sent /robot/cmd_vel -> Linear X: {cmd.linear.x:.2f} m/s, Angular Z: {cmd.angular.z:.2f} rad/s"
          )


  def main(args=None):
      rclpy.init(args=args)
      node = VelocityPublisher()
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

### Step 2: Python Velocity Subscriber (`ros2_learning_topics/velocity_subscriber.py`)
- **Terminal:**
  ```bash
  cd ~/ros2_basics_ws/src/ros2_learning_topics/ros2_learning_topics
  touch velocity_subscriber.py
  chmod +x velocity_subscriber.py
  gedit velocity_subscriber.py &
  ```
- **File Content:**
  ```python
  #!/usr/bin/env python3
  import rclpy
  from rclpy.executors import ExternalShutdownException
  from rclpy.node import Node
  from geometry_msgs.msg import Twist


  class VelocitySubscriber(Node):
      def __init__(self, topic: str = '/robot/cmd_vel'):
          super().__init__('velocity_subscriber')
          self.received_samples = 0
          self.subscription = self.create_subscription(
              Twist,
              topic,
              self._velocity_callback,
              10
          )
          self.get_logger().info(f"VelocitySubscriber waiting for commands on '{topic}'...")

      def _velocity_callback(self, msg: Twist):
          self.received_samples += 1
          self.get_logger().info(
              f"[ROBOT SPEED] Linear: {msg.linear.x:.2f} m/s | Angular: {msg.angular.z:.2f} rad/s (Sample #{self.received_samples})"
          )


  def main(args=None):
      rclpy.init(args=args)
      node = VelocitySubscriber()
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

#### Step 3.1: C++ Velocity Publisher Header (`include/ros2_learning_topics/velocity_publisher.hpp`)
- **Terminal:**
  ```bash
  mkdir -p ~/ros2_basics_ws/src/ros2_learning_topics/include/ros2_learning_topics
  cd ~/ros2_basics_ws/src/ros2_learning_topics/include/ros2_learning_topics
  touch velocity_publisher.hpp
  gedit velocity_publisher.hpp &
  ```
- **File Content:**
  ```cpp
  #pragma once

  #include <chrono>
  #include <memory>
  #include "rclcpp/rclcpp.hpp"
  #include "geometry_msgs/msg/twist.hpp"

  namespace ros2_learning_topics
  {

  class VelocityPublisher : public rclcpp::Node
  {
  public:
    explicit VelocityPublisher(const rclcpp::NodeOptions & options = rclcpp::NodeOptions());
    virtual ~VelocityPublisher() = default;

  private:
    void timer_callback();

    rclcpp::Publisher<geometry_msgs::msg::Twist>::SharedPtr publisher_;
    rclcpp::TimerBase::SharedPtr timer_;
    size_t step_;
  };

  }  // namespace ros2_learning_topics
  ```

---

### Step 3.2: C++ Velocity Publisher Implementation (`src/velocity_publisher.cpp`)
- **Terminal:**
  ```bash
  mkdir -p ~/ros2_basics_ws/src/ros2_learning_topics/src
  cd ~/ros2_basics_ws/src/ros2_learning_topics/src
  touch velocity_publisher.cpp
  gedit velocity_publisher.cpp &
  ```
- **File Content:**
  ```cpp
  #include "ros2_learning_topics/velocity_publisher.hpp"

  #include <chrono>
  #include <cmath>

  using namespace std::chrono_literals;

  namespace ros2_learning_topics
  {

  VelocityPublisher::VelocityPublisher(const rclcpp::NodeOptions & options)
  : Node("velocity_publisher_cpp", options), step_(0)
  {
    publisher_ = this->create_publisher<geometry_msgs::msg::Twist>("/robot/cmd_vel", 10);
    timer_ = this->create_wall_timer(
      200ms,
      std::bind(&VelocityPublisher::timer_callback, this));
    RCLCPP_INFO(this->get_logger(), "VelocityPublisher (C++) active on '/robot/cmd_vel' at 5.0 Hz.");
  }

  void VelocityPublisher::timer_callback()
  {
    step_++;
    auto msg = geometry_msgs::msg::Twist();
    msg.linear.x = 0.5 + 0.2 * std::sin(step_ * 0.1);
    msg.angular.z = 0.3 * std::cos(step_ * 0.1);

    publisher_->publish(msg);
    RCLCPP_INFO(
      this->get_logger(),
      "Sent /robot/cmd_vel (C++) -> Linear X: %.2f m/s, Angular Z: %.2f rad/s",
      msg.linear.x, msg.angular.z);
  }

  }  // namespace ros2_learning_topics

  int main(int argc, char * argv[])
  {
    rclcpp::init(argc, argv);
    auto node = std::make_shared<ros2_learning_topics::VelocityPublisher>();
    rclcpp::spin(node);
    rclcpp::shutdown();
    return 0;
  }
  ```

---

### Step 4.1: C++ Velocity Subscriber Header (`include/ros2_learning_topics/velocity_subscriber.hpp`)
- **Terminal:**
  ```bash
  cd ~/ros2_basics_ws/src/ros2_learning_topics/include/ros2_learning_topics
  touch velocity_subscriber.hpp
  gedit velocity_subscriber.hpp &
  ```
- **File Content:**
  ```cpp
  #pragma once

  #include <memory>
  #include "rclcpp/rclcpp.hpp"
  #include "geometry_msgs/msg/twist.hpp"

  namespace ros2_learning_topics
  {

  class VelocitySubscriber : public rclcpp::Node
  {
  public:
    explicit VelocitySubscriber(const rclcpp::NodeOptions & options = rclcpp::NodeOptions());
    virtual ~VelocitySubscriber() = default;

  private:
    void topic_callback(const geometry_msgs::msg::Twist::SharedPtr msg);

    rclcpp::Subscription<geometry_msgs::msg::Twist>::SharedPtr subscription_;
    size_t received_samples_;
  };

  }  // namespace ros2_learning_topics
  ```

---

### Step 4.2: C++ Velocity Subscriber Implementation (`src/velocity_subscriber.cpp`)
- **Terminal:**
  ```bash
  cd ~/ros2_basics_ws/src/ros2_learning_topics/src
  touch velocity_subscriber.cpp
  gedit velocity_subscriber.cpp &
  ```
- **File Content:**
  ```cpp
  #include "ros2_learning_topics/velocity_subscriber.hpp"

  namespace ros2_learning_topics
  {

  VelocitySubscriber::VelocitySubscriber(const rclcpp::NodeOptions & options)
  : Node("velocity_subscriber_cpp", options), received_samples_(0)
  {
    subscription_ = this->create_subscription<geometry_msgs::msg::Twist>(
      "/robot/cmd_vel",
      10,
      std::bind(&VelocitySubscriber::topic_callback, this, std::placeholders::_1));
    RCLCPP_INFO(this->get_logger(), "VelocitySubscriber (C++) waiting for commands on '/robot/cmd_vel'...");
  }

  void VelocitySubscriber::topic_callback(const geometry_msgs::msg::Twist::SharedPtr msg)
  {
    received_samples_++;
    RCLCPP_INFO(
      this->get_logger(),
      "[ROBOT SPEED C++] Linear: %.2f m/s | Angular: %.2f rad/s (Sample #%zu)",
      msg->linear.x, msg->angular.z, received_samples_);
  }

  }  // namespace ros2_learning_topics

  int main(int argc, char * argv[])
  {
    rclcpp::init(argc, argv);
    auto node = std::make_shared<ros2_learning_topics::VelocitySubscriber>();
    rclcpp::spin(node);
    rclcpp::shutdown();
    return 0;
  }
  ```


---

### Step 5: Package Manifest (`package.xml`)
- **Terminal:**
  ```bash
  cd ~/ros2_basics_ws/src/ros2_learning_topics
  touch package.xml
  gedit package.xml &
  ```
- **File Content:**
  ```xml
  <?xml version="1.0"?>
  <?xml-model href="http://download.ros.org/schema/package_format3.xsd" schematypens="http://www.w3.org/2001/XMLSchema"?>
  <package format="3">
    <name>ros2_learning_topics</name>
    <version>1.0.0</version>
    <description>Lesson 02: ROS 2 Topics, Publishers, and Subscribers (Python &amp; C++)</description>
    <maintainer email="rahul.r.joshua123@gmail.com">Rahul Ramasamy</maintainer>
    <author email="rahul.r.joshua123@gmail.com">Rahul Ramasamy</author>
    <license>MIT</license>

    <buildtool_depend>ament_cmake</buildtool_depend>
    <buildtool_depend>ament_cmake_python</buildtool_depend>

    <depend>rclcpp</depend>
    <depend>rclpy</depend>
    <depend>geometry_msgs</depend>
    <depend>std_msgs</depend>

    <export>
      <build_type>ament_cmake</build_type>
    </export>
  </package>
  ```

---

### Step 6: CMake Build Configuration (`CMakeLists.txt`)
- **Terminal:**
  ```bash
  cd ~/ros2_basics_ws/src/ros2_learning_topics
  touch CMakeLists.txt
  gedit CMakeLists.txt &
  ```
- **File Content:**
  ```cmake
  cmake_minimum_required(VERSION 3.8)
  project(ros2_learning_topics)

  if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    add_compile_options(-Wall -Wextra -Wpedantic)
  endif()

  find_package(ament_cmake REQUIRED)
  find_package(ament_cmake_python REQUIRED)
  find_package(rclcpp REQUIRED)
  find_package(rclpy REQUIRED)
  find_package(geometry_msgs REQUIRED)
  find_package(std_msgs REQUIRED)

  include_directories(include)

  # C++ Executables
  add_executable(velocity_publisher_cpp src/velocity_publisher.cpp)
  ament_target_dependencies(velocity_publisher_cpp rclcpp geometry_msgs)

  add_executable(velocity_subscriber_cpp src/velocity_subscriber.cpp)
  ament_target_dependencies(velocity_subscriber_cpp rclcpp geometry_msgs)

  install(TARGETS
    velocity_publisher_cpp
    velocity_subscriber_cpp
    DESTINATION lib/${PROJECT_NAME}
  )

  # Python Package
  ament_python_install_package(${PROJECT_NAME})

  # Python Executables
  install(PROGRAMS
    ros2_learning_topics/velocity_publisher.py
    DESTINATION lib/${PROJECT_NAME}
    RENAME velocity_publisher
  )
  install(PROGRAMS
    ros2_learning_topics/velocity_publisher.py
    DESTINATION lib/${PROJECT_NAME}
    RENAME velocity_publisher_py
  )
  install(PROGRAMS
    ros2_learning_topics/velocity_subscriber.py
    DESTINATION lib/${PROJECT_NAME}
    RENAME velocity_subscriber
  )
  # Optional / Challenge Solutions (built automatically if solutions/ files are present)
  if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/solutions/cmd_vel_multiplexer.py")
    install(PROGRAMS
      solutions/cmd_vel_multiplexer.py
      DESTINATION lib/${PROJECT_NAME}
      RENAME cmd_vel_multiplexer
    )
    install(PROGRAMS
      solutions/cmd_vel_multiplexer.py
      DESTINATION lib/${PROJECT_NAME}
      RENAME cmd_vel_multiplexer_py
    )
  endif()

  if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/solutions/velocity_filter_node.py")
    install(PROGRAMS
      solutions/velocity_filter_node.py
      DESTINATION lib/${PROJECT_NAME}
      RENAME velocity_filter_node
    )
    install(PROGRAMS
      solutions/velocity_filter_node.py
      DESTINATION lib/${PROJECT_NAME}
      RENAME velocity_filter_node_py
    )
  endif()

  if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/solutions/cmd_vel_multiplexer.cpp")
    add_executable(cmd_vel_multiplexer_cpp solutions/cmd_vel_multiplexer.cpp)
    ament_target_dependencies(cmd_vel_multiplexer_cpp rclcpp geometry_msgs std_msgs)
    install(TARGETS cmd_vel_multiplexer_cpp DESTINATION lib/${PROJECT_NAME})
  endif()

  if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/solutions/velocity_filter_node.cpp")
    add_executable(velocity_filter_node_cpp solutions/velocity_filter_node.cpp)
    ament_target_dependencies(velocity_filter_node_cpp rclcpp geometry_msgs)
    install(TARGETS velocity_filter_node_cpp DESTINATION lib/${PROJECT_NAME})
  endif()

  install(DIRECTORY include/
    DESTINATION include
  )

  ament_package()
  ```

---

## 🔨 Workspace Build & Sourcing

```bash
cd ~/ros2_basics_ws
source /opt/ros/humble/setup.bash
colcon build --symlink-install --packages-select ros2_learning_topics
source install/setup.bash
```

---

## ▶️ Running Multi-Terminal Experiments & Cross-Language Communication

### Experiment 1: Python Publisher $\rightarrow$ C++ Subscriber
- **Terminal 1 (Python Publisher):**
  ```bash
  source /opt/ros/humble/setup.bash && source ~/ros2_basics_ws/install/setup.bash
  ros2 run ros2_learning_topics velocity_publisher_py
  ```
- **Terminal 2 (C++ Subscriber):**
  ```bash
  source /opt/ros/humble/setup.bash && source ~/ros2_basics_ws/install/setup.bash
  ros2 run ros2_learning_topics velocity_subscriber_cpp
  ```

### Experiment 2: C++ Publisher $\rightarrow$ Python Subscriber
- **Terminal 1 (C++ Publisher):**
  ```bash
  source /opt/ros/humble/setup.bash && source ~/ros2_basics_ws/install/setup.bash
  ros2 run ros2_learning_topics velocity_publisher_cpp
  ```
- **Terminal 2 (Python Subscriber):**
  ```bash
  source /opt/ros/humble/setup.bash && source ~/ros2_basics_ws/install/setup.bash
  ros2 run ros2_learning_topics velocity_subscriber_py
  ```

---

## 🔎 Useful ROS 2 Topic CLI Commands

- **List active topics:**
  ```bash
  ros2 topic list
  ```
- **Echo live topic data:**
  ```bash
  ros2 topic echo /robot/cmd_vel
  ```
- **Inspect topic publisher/subscriber count:**
  ```bash
  ros2 topic info /robot/cmd_vel
  ```
- **Measure publishing frequency:**
  ```bash
  ros2 topic hz /robot/cmd_vel
  ```

---

## ⚠️ Common Beginner Pitfalls & Troubleshooting

| Symptom | Cause | Solution |
| :--- | :--- | :--- |
| **`Subscriber receives no data`** | Topic name mismatch or publisher not running | Compare `ros2 topic list` with `ros2 topic info /robot/cmd_vel`. Ensure leading `/` is consistent. |
| **`Message type incompatible`** | Publisher and subscriber use different message definitions | Verify topic type with `ros2 topic type /robot/cmd_vel` (`geometry_msgs/msg/Twist`). |

---

## 💡 Practice Questions

### Question 1: Velocity Multiplexer Node
How do you build a multiplexer node that subscribes to `/robot/nav_cmd_vel` (autonomous) and `/robot/teleop_cmd_vel` (manual), routing only the active command to `/robot/cmd_vel` based on `/robot/enable_autonomous`?

### Question 2: Topic Introspection via CLI
How do you determine the publishing frequency and bandwidth of `/robot/cmd_vel` purely from the CLI?

---

## 🧩 Questions and Solutions

### Question 1: Velocity Multiplexer Node
**Task:** Implement a multiplexer node in Python and C++ that switches between autonomous and manual control streams.

### Solution 1: Velocity Multiplexer & Safety Filter Implementation

The complete implementations for both challenges in Python and C++ (including header files `include/ros2_learning_topics/cmd_vel_multiplexer.hpp` and `include/ros2_learning_topics/velocity_filter_node.hpp`) are documented in detail in [solutions/README.md](solutions/README.md).

#### 1. Python Multiplexer (`solutions/cmd_vel_multiplexer.py`):
```bash
python3 ~/ros2_basics_ws/src/ros2_learning_topics/solutions/cmd_vel_multiplexer.py
```

#### 2. Python Velocity Filter (`solutions/velocity_filter_node.py`):
```bash
python3 ~/ros2_basics_ws/src/ros2_learning_topics/solutions/velocity_filter_node.py
```

#### 3. C++ Multiplexer & Filter Executables:
Built and executed via ROS 2:
```bash
ros2 run ros2_learning_topics cmd_vel_multiplexer_cpp
ros2 run ros2_learning_topics velocity_filter_node_cpp
```

For the complete standalone source code listings, headers, and architectural diagrams, see **[solutions/README.md](solutions/README.md)**.

---

### Question 2: Topic Introspection via CLI
**Solution:**

#### Measure Publishing Frequency (Hz):
```bash
ros2 topic hz /robot/cmd_vel
```

#### Measure Topic Bandwidth (bytes/sec):
```bash
ros2 topic bw /robot/cmd_vel
```

---

## 🔄 Curriculum Flow: Transition to Lesson 03

```mermaid
flowchart LR
    L2["Lesson 02: Topics\n(Continuous Asynchronous Streaming)"] -->|Synchronous Request-Response| L3["Lesson 03: Services\n(Blocking Two-Way Transactions)"]
```

- ⬅️ **Previous Lesson:** [Lesson 01: Basics & Nodes](../ros2_learning_nodes/README.md)
- ➡️ **Next Lesson:** [Lesson 03: Services & Clients](../ros2_learning_services/README.md)
