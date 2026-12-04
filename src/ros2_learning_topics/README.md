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
│       ├── velocity_filter_node.hpp            # Header for velocity filter solution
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
│   ├── velocity_filter_node.py                 # Python velocity threshold filter solution
│   └── velocity_filter_node.cpp                # C++ velocity threshold filter solution
└── README.md                                   # This lesson guide
```

---

## ✍️ Step-by-Step File Creation (Source Files First)

Follow the hands-on workflow: create all source files in `src/` and `ros2_learning_topics/` first using `touch`, open with `gedit`, paste the code, and save. Package metadata (`package.xml` and `CMakeLists.txt`) is documented at the end of this stage.

---

### Step 1: Package Directories & Python Velocity Publisher (`ros2_learning_topics/velocity_publisher.py`)
- **Purpose:** Publishes sinusoidal linear and angular velocities to `/robot/cmd_vel` at 5 Hz.
- **Terminal:**
  ```bash
  mkdir -p ~/ros2_basics_ws/src/ros2_learning_topics/include/ros2_learning_topics
  mkdir -p ~/ros2_basics_ws/src/ros2_learning_topics/src
  mkdir -p ~/ros2_basics_ws/src/ros2_learning_topics/ros2_learning_topics
  cd ~/ros2_basics_ws/src/ros2_learning_topics/ros2_learning_topics
  touch __init__.py velocity_publisher.py
  chmod +x velocity_publisher.py
  gedit velocity_publisher.py &
  ```
- **File Content:**
  ```python
  #!/usr/bin/env python3
  """
  Lesson 02: Virtual Robot Velocity Publisher
  Publishes geometry_msgs/msg/Twist commands to control simulated robot velocity.

  Author: Rahul Ramasamy
  Email: rahul.r.joshua123@gmail.com
  GitHub: https://github.com/rahul-r-joshua
  Portfolio: https://rahul-r-joshua.github.io/portfolio/
  """

  import math
  import rclpy
  from rclpy.executors import ExternalShutdownException
  from rclpy.node import Node
  from geometry_msgs.msg import Twist


  class VelocityPublisher(Node):
      def __init__(self, topic: str = '/robot/cmd_vel', rate_hz: float = 5.0):
          super().__init__('velocity_publisher')
          self.topic = topic
          self.publisher_ = self.create_publisher(Twist, self.topic, 10)
          self.step = 0

          self.timer = self.create_timer(1.0 / rate_hz, self._timer_callback)
          self.get_logger().info(f"VelocityPublisher active on '{self.topic}' at {rate_hz} Hz.")

      def _timer_callback(self):
          cmd = Twist()
          self.step += 1

          # Simulate a smoothly oscillating linear and angular velocity
          cmd.linear.x = 0.5 + 0.2 * math.sin(self.step * 0.1)
          cmd.linear.y = 0.0
          cmd.linear.z = 0.0

          cmd.angular.x = 0.0
          cmd.angular.y = 0.0
          cmd.angular.z = 0.3 * math.cos(self.step * 0.1)

          self.publisher_.publish(cmd)
          self.get_logger().info(
              f"Sent {self.topic} -> Linear X: {cmd.linear.x:.2f} m/s, Angular Z: {cmd.angular.z:.2f} rad/s"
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
  """
  Lesson 02: Virtual Robot Velocity Subscriber
  Subscribes to '/robot/cmd_vel' and computes telemetry statistics.

  Author: Rahul Ramasamy
  Email: rahul.r.joshua123@gmail.com
  GitHub: https://github.com/rahul-r-joshua
  Portfolio: https://rahul-r-joshua.github.io/portfolio/
  """

  import rclpy
  from rclpy.executors import ExternalShutdownException
  from rclpy.node import Node
  from geometry_msgs.msg import Twist


  class VelocitySubscriber(Node):
      def __init__(self, topic: str = '/robot/cmd_vel'):
          super().__init__('velocity_subscriber')
          self.topic = topic
          self.received_samples = 0
          self.last_linear_speed = 0.0
          self.last_angular_speed = 0.0

          self.subscription = self.create_subscription(
              Twist,
              self.topic,
              self._velocity_callback,
              10
          )
          self.get_logger().info(f"VelocitySubscriber waiting for commands on '{self.topic}'...")

      def _velocity_callback(self, msg: Twist):
          self.received_samples += 1
          self.last_linear_speed = msg.linear.x
          self.last_angular_speed = msg.angular.z

          # Display formatted speed telemetry
          self.get_logger().info(
              f"[ROBOT SPEED] Linear: {msg.linear.x:.2f} m/s | Angular: {msg.angular.z:.2f} rad/s "
              f"(Sample #{self.received_samples})"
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
  #include "geometry_msgs/msg/twist.hpp"

  namespace ros2_learning_topics
  {

  class VelocityPublisher : public rclcpp::Node
  {
  public:
    VelocityPublisher();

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
  /**
   * Author: Rahul Ramasamy
   * Email: rahul.r.joshua123@gmail.com
   * GitHub: https://github.com/rahul-r-joshua
   * Portfolio: https://rahul-r-joshua.github.io/portfolio/
   */

  #include "ros2_learning_topics/velocity_publisher.hpp"
  #include <cmath>

  using namespace std::chrono_literals;

  namespace ros2_learning_topics
  {

  VelocityPublisher::VelocityPublisher()
  : Node("velocity_publisher_cpp"), step_(0)
  {
    publisher_ = this->create_publisher<geometry_msgs::msg::Twist>("/robot/cmd_vel", 10);
    timer_ = this->create_wall_timer(
      200ms,  // 5 Hz
      std::bind(&VelocityPublisher::timer_callback, this));
    RCLCPP_INFO(this->get_logger(), "VelocityPublisher (C++) active on '/robot/cmd_vel' at 5.0 Hz.");
  }

  void VelocityPublisher::timer_callback()
  {
    step_++;
    auto msg = geometry_msgs::msg::Twist();
    msg.linear.x = 0.5 + 0.2 * std::sin(step_ * 0.1);
    msg.linear.y = 0.0;
    msg.linear.z = 0.0;
    msg.angular.x = 0.0;
    msg.angular.y = 0.0;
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

  class VelocitySubscriber : public rclcpp::Node
  {
  public:
    VelocitySubscriber();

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
  /**
   * Author: Rahul Ramasamy
   * Email: rahul.r.joshua123@gmail.com
   * GitHub: https://github.com/rahul-r-joshua
   * Portfolio: https://rahul-r-joshua.github.io/portfolio/
   */

  #include "ros2_learning_topics/velocity_subscriber.hpp"

  namespace ros2_learning_topics
  {

  VelocitySubscriber::VelocitySubscriber()
  : Node("velocity_subscriber_cpp"), received_samples_(0)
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

### Step 4b: Simple String Publisher & Subscriber (`/chatter`, Python & C++)

#### 1. Python Simple Publisher (`ros2_learning_topics/simple_publisher.py`)
```bash
cd ~/ros2_basics_ws/src/ros2_learning_topics/ros2_learning_topics
touch simple_publisher.py && chmod +x simple_publisher.py
gedit simple_publisher.py &
```
```python
#!/usr/bin/env python3
"""
Lesson 02: Simple Publisher
Publishes std_msgs/msg/String messages periodically over topic '/chatter'.

Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
"""

import rclpy
from rclpy.executors import ExternalShutdownException
from rclpy.node import Node
from std_msgs.msg import String


class SimplePublisher(Node):
    def __init__(self, publish_rate_hz: float = 2.0):
        super().__init__('simple_publisher')
        self.count = 0
        self.topic_name = '/chatter'

        # Create a publisher on topic '/chatter' with queue depth 10
        self.publisher_ = self.create_publisher(String, self.topic_name, 10)

        # Periodic timer based on requested frequency
        timer_period = 1.0 / publish_rate_hz
        self.timer = self.create_timer(timer_period, self._publish_message)
        self.get_logger().info(
            f"SimplePublisher initialized. Publishing on '{self.topic_name}' at {publish_rate_hz} Hz."
        )

    def _publish_message(self):
        msg = String()
        self.count += 1
        msg.data = f"Hello ROS 2 World: message #{self.count}"
        self.publisher_.publish(msg)
        self.get_logger().info(f"Published: '{msg.data}'")


def main(args=None):
    rclpy.init(args=args)
    node = SimplePublisher()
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

#### 2. Python Simple Subscriber (`ros2_learning_topics/simple_subscriber.py`)
```bash
cd ~/ros2_basics_ws/src/ros2_learning_topics/ros2_learning_topics
touch simple_subscriber.py && chmod +x simple_subscriber.py
gedit simple_subscriber.py &
```
```python
#!/usr/bin/env python3
"""
Lesson 02: Simple Subscriber
Listens to std_msgs/msg/String messages on topic '/chatter' and logs them.

Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
"""

import rclpy
from rclpy.executors import ExternalShutdownException
from rclpy.node import Node
from std_msgs.msg import String


class SimpleSubscriber(Node):
    def __init__(self):
        super().__init__('simple_subscriber')
        self.topic_name = '/chatter'
        self.message_count = 0

        # Create subscription with matching queue depth
        self.subscription = self.create_subscription(
            String,
            self.topic_name,
            self._listener_callback,
            10
        )
        self.get_logger().info(f"SimpleSubscriber listening on '{self.topic_name}'...")

    def _listener_callback(self, msg: String):
        self.message_count += 1
        self.get_logger().info(f"Received #{self.message_count}: '{msg.data}'")


def main(args=None):
    rclpy.init(args=args)
    node = SimpleSubscriber()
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

#### 3. C++ Simple Publisher (`include/ros2_learning_topics/simple_publisher.hpp` & `src/simple_publisher.cpp`)
```bash
cd ~/ros2_basics_ws/src/ros2_learning_topics
touch include/ros2_learning_topics/simple_publisher.hpp src/simple_publisher.cpp
gedit include/ros2_learning_topics/simple_publisher.hpp src/simple_publisher.cpp &
```
`include/ros2_learning_topics/simple_publisher.hpp`:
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
#include <string>
#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/string.hpp"

namespace ros2_learning_topics
{

class SimplePublisher : public rclcpp::Node
{
public:
  SimplePublisher();

private:
  void timer_callback();

  rclcpp::Publisher<std_msgs::msg::String>::SharedPtr publisher_;
  rclcpp::TimerBase::SharedPtr timer_;
  size_t count_;
};

}  // namespace ros2_learning_topics
```
`src/simple_publisher.cpp`:
```cpp
/**
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#include "ros2_learning_topics/simple_publisher.hpp"

using namespace std::chrono_literals;

namespace ros2_learning_topics
{

SimplePublisher::SimplePublisher()
: Node("simple_publisher_cpp"), count_(0)
{
  publisher_ = this->create_publisher<std_msgs::msg::String>("/chatter", 10);
  timer_ = this->create_wall_timer(
    1000ms,
    std::bind(&SimplePublisher::timer_callback, this));
  RCLCPP_INFO(this->get_logger(), "SimplePublisher (C++) broadcasting on '/chatter' at 1 Hz.");
}

void SimplePublisher::timer_callback()
{
  auto message = std_msgs::msg::String();
  message.data = "Hello from C++ Publisher! Count: " + std::to_string(count_++);
  publisher_->publish(message);
  RCLCPP_INFO(this->get_logger(), "Published: '%s'", message.data.c_str());
}

}  // namespace ros2_learning_topics

int main(int argc, char * argv[])
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<ros2_learning_topics::SimplePublisher>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
```

#### 4. C++ Simple Subscriber (`include/ros2_learning_topics/simple_subscriber.hpp` & `src/simple_subscriber.cpp`)
```bash
cd ~/ros2_basics_ws/src/ros2_learning_topics
touch include/ros2_learning_topics/simple_subscriber.hpp src/simple_subscriber.cpp
gedit include/ros2_learning_topics/simple_subscriber.hpp src/simple_subscriber.cpp &
```
`include/ros2_learning_topics/simple_subscriber.hpp`:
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
#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/string.hpp"

namespace ros2_learning_topics
{

class SimpleSubscriber : public rclcpp::Node
{
public:
  SimpleSubscriber();

private:
  void topic_callback(const std_msgs::msg::String::SharedPtr msg);

  rclcpp::Subscription<std_msgs::msg::String>::SharedPtr subscription_;
};

}  // namespace ros2_learning_topics
```
`src/simple_subscriber.cpp`:
```cpp
/**
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#include "ros2_learning_topics/simple_subscriber.hpp"

namespace ros2_learning_topics
{

SimpleSubscriber::SimpleSubscriber()
: Node("simple_subscriber_cpp")
{
  subscription_ = this->create_subscription<std_msgs::msg::String>(
    "/chatter",
    10,
    std::bind(&SimpleSubscriber::topic_callback, this, std::placeholders::_1));
  RCLCPP_INFO(this->get_logger(), "SimpleSubscriber (C++) listening on '/chatter'...");
}

void SimpleSubscriber::topic_callback(const std_msgs::msg::String::SharedPtr msg)
{
  RCLCPP_INFO(this->get_logger(), "Received: '%s'", msg->data.c_str());
}

}  // namespace ros2_learning_topics

int main(int argc, char * argv[])
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<ros2_learning_topics::SimpleSubscriber>();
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
  <!--
    Author: Rahul Ramasamy
    Email: rahul.r.joshua123@gmail.com
    GitHub: https://github.com/rahul-r-joshua
    Portfolio: https://rahul-r-joshua.github.io/portfolio/
  -->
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
  # Author: Rahul Ramasamy
  # Email: rahul.r.joshua123@gmail.com
  # GitHub: https://github.com/rahul-r-joshua
  # Portfolio: https://rahul-r-joshua.github.io/portfolio/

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
  add_executable(simple_publisher_cpp src/simple_publisher.cpp)
  ament_target_dependencies(simple_publisher_cpp rclcpp std_msgs)

  add_executable(simple_subscriber_cpp src/simple_subscriber.cpp)
  ament_target_dependencies(simple_subscriber_cpp rclcpp std_msgs)

  add_executable(velocity_publisher_cpp src/velocity_publisher.cpp)
  ament_target_dependencies(velocity_publisher_cpp rclcpp geometry_msgs)

  add_executable(velocity_subscriber_cpp src/velocity_subscriber.cpp)
  ament_target_dependencies(velocity_subscriber_cpp rclcpp geometry_msgs)

  install(TARGETS
    simple_publisher_cpp
    simple_subscriber_cpp
    velocity_publisher_cpp
    velocity_subscriber_cpp
    DESTINATION lib/${PROJECT_NAME}
  )

  # Python Package
  ament_python_install_package(${PROJECT_NAME})

  # Python Executables
  install(PROGRAMS
    ros2_learning_topics/simple_publisher.py
    DESTINATION lib/${PROJECT_NAME}
    RENAME simple_publisher
  )
  install(PROGRAMS
    ros2_learning_topics/simple_publisher.py
    DESTINATION lib/${PROJECT_NAME}
    RENAME simple_publisher_py
  )
  install(PROGRAMS
    ros2_learning_topics/simple_subscriber.py
    DESTINATION lib/${PROJECT_NAME}
    RENAME simple_subscriber
  )
  install(PROGRAMS
    ros2_learning_topics/simple_subscriber.py
    DESTINATION lib/${PROJECT_NAME}
    RENAME simple_subscriber_py
  )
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
  install(PROGRAMS
    ros2_learning_topics/velocity_subscriber.py
    DESTINATION lib/${PROJECT_NAME}
    RENAME velocity_subscriber_py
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
  source ~/ros2_basics_ws/install/setup.bash
  ros2 run ros2_learning_topics velocity_publisher_py
  ```
  *What this runs:* Starts the Python velocity publisher, which sends smooth wave-like forward (`linear.x`) and turning (`angular.z`) speed commands to `/robot/cmd_vel` 5 times every second (5 Hz).

  *Expected Output (Terminal 1):*
  ```text
  [INFO] [<timestamp>] [velocity_publisher]: VelocityPublisher active on '/robot/cmd_vel' at 5.0 Hz.
  [INFO] [<timestamp>] [velocity_publisher]: Sent /robot/cmd_vel -> Linear X: 0.52 m/s, Angular Z: 0.30 rad/s
  [INFO] [<timestamp>] [velocity_publisher]: Sent /robot/cmd_vel -> Linear X: 0.54 m/s, Angular Z: 0.29 rad/s
  ```
  *What the output means:* Each line shows one `Twist` speed message leaving the publisher—telling a robot how fast to drive forward (m/s) and spin (rad/s).

- **Terminal 2 (C++ Subscriber):**
  ```bash
  source ~/ros2_basics_ws/install/setup.bash
  ros2 run ros2_learning_topics velocity_subscriber_cpp
  ```
  *What this runs:* Starts the C++ subscriber node, which listens on `/robot/cmd_vel` and prints every velocity message sent by the Python publisher.

  *Expected Output (Terminal 2):*
  ```text
  [INFO] [<timestamp>] [velocity_subscriber_cpp]: VelocitySubscriber (C++) waiting for commands on '/robot/cmd_vel'...
  [INFO] [<timestamp>] [velocity_subscriber_cpp]: [ROBOT SPEED C++] Linear: 0.52 m/s | Angular: 0.30 rad/s (Sample #1)
  [INFO] [<timestamp>] [velocity_subscriber_cpp]: [ROBOT SPEED C++] Linear: 0.54 m/s | Angular: 0.29 rad/s (Sample #2)
  ```
  *What the output means:* A C++ program is reading data straight from a Python program over ROS 2, and `Sample #1`, `#2`, ... counts every message received.

### Experiment 2: C++ Publisher $\rightarrow$ Python Subscriber

> [!CAUTION]
> **Stop Experiment 1 First**
>
> Press **`Ctrl+C`** in Experiment 1's terminals before starting Experiment 2. Both `velocity_publisher_py` and `velocity_publisher_cpp` publish to the same `/robot/cmd_vel` topic — leaving both running mixes two velocity streams at the subscriber.

- **Terminal 1 (C++ Publisher):**
  ```bash
  source ~/ros2_basics_ws/install/setup.bash
  ros2 run ros2_learning_topics velocity_publisher_cpp
  ```
  *What this runs:* Starts the C++ velocity publisher, sending the same 5 Hz `Twist` velocity stream onto `/robot/cmd_vel` from C++.

  *Expected Output (Terminal 1):*
  ```text
  [INFO] [<timestamp>] [velocity_publisher_cpp]: VelocityPublisher (C++) active on '/robot/cmd_vel' at 5.0 Hz.
  [INFO] [<timestamp>] [velocity_publisher_cpp]: Sent /robot/cmd_vel (C++) -> Linear X: 0.52 m/s, Angular Z: 0.30 rad/s
  [INFO] [<timestamp>] [velocity_publisher_cpp]: Sent /robot/cmd_vel (C++) -> Linear X: 0.54 m/s, Angular Z: 0.29 rad/s
  ```
  *What the output means:* The C++ node is now publishing speed commands 5 times per second on `/robot/cmd_vel`.

- **Terminal 2 (Python Subscriber):**
  ```bash
  source ~/ros2_basics_ws/install/setup.bash
  ros2 run ros2_learning_topics velocity_subscriber_py
  ```
  *What this runs:* Starts the Python subscriber, listening to `/robot/cmd_vel` and printing the velocity numbers sent by the C++ publisher.

  *Expected Output (Terminal 2):*
  ```text
  [INFO] [<timestamp>] [velocity_subscriber]: VelocitySubscriber waiting for commands on '/robot/cmd_vel'...
  [INFO] [<timestamp>] [velocity_subscriber]: [ROBOT SPEED] Linear: 0.52 m/s | Angular: 0.30 rad/s (Sample #1)
  [INFO] [<timestamp>] [velocity_subscriber]: [ROBOT SPEED] Linear: 0.54 m/s | Angular: 0.29 rad/s (Sample #2)
  ```
  *What the output means:* Cross-language communication works in reverse too—Python receives the C++ messages seamlessly without knowing what language sent them.

### Experiment 3: Simple String Publisher & Subscriber (`/chatter`)

> [!NOTE]
> **Separate Topic (`/chatter` vs. `/robot/cmd_vel`)**
>
> Unlike Experiments 1–2 (which stream `geometry_msgs/msg/Twist` on `/robot/cmd_vel`), `simple_publisher` and `simple_subscriber` send plain text (`std_msgs/msg/String`) on `/chatter`.

- **Terminal 1 (Python or C++ Publisher):**
  ```bash
  source ~/ros2_basics_ws/install/setup.bash
  ros2 run ros2_learning_topics simple_publisher        # or simple_publisher_cpp
  ```
  *What this runs:* Starts a text publisher on `/chatter` (Python `simple_publisher` sends twice per second at 2.0 Hz; C++ `simple_publisher_cpp` sends once per second at 1 Hz).

  *Expected Output (Terminal 1, Python `simple_publisher`):*
  ```text
  [INFO] [<timestamp>] [simple_publisher]: SimplePublisher initialized. Publishing on '/chatter' at 2.0 Hz.
  [INFO] [<timestamp>] [simple_publisher]: Published: 'Hello ROS 2 World: message #1'
  [INFO] [<timestamp>] [simple_publisher]: Published: 'Hello ROS 2 World: message #2'
  ```
  *What the output means:* Each line shows a plain text message (`std_msgs/msg/String`) being broadcast onto `/chatter`. (If you run `simple_publisher_cpp` instead, it logs `Published: 'Hello from C++ Publisher! Count: 0'`, `Count: 1`, etc.)

- **Terminal 2 (Python or C++ Subscriber):**
  ```bash
  source ~/ros2_basics_ws/install/setup.bash
  ros2 run ros2_learning_topics simple_subscriber_cpp   # or simple_subscriber
  ```
  *What this runs:* Starts a text subscriber listening on `/chatter` and printing every greeting sent by Terminal 1.

  *Expected Output (Terminal 2, C++ `simple_subscriber_cpp`):*
  ```text
  [INFO] [<timestamp>] [simple_subscriber_cpp]: SimpleSubscriber (C++) listening on '/chatter'...
  [INFO] [<timestamp>] [simple_subscriber_cpp]: Received: 'Hello ROS 2 World: message #1'
  [INFO] [<timestamp>] [simple_subscriber_cpp]: Received: 'Hello ROS 2 World: message #2'
  ```
  *What the output means:* Every text message published in Terminal 1 appears here right away. (If you run Python `simple_subscriber` instead, it prints `Received #1: '...'`, `Received #2: '...'`.)

---

## 🔎 Useful ROS 2 Topic CLI Commands

Open a new terminal while Experiment 1, 2, or 3 is running:

- **List active topics:**
  ```bash
  source ~/ros2_basics_ws/install/setup.bash
  ros2 topic list
  ```
  *What this checks:* Lists all topic channels currently active in ROS 2.

  *Expected Output (during Experiment 1 or 2):*
  ```text
  /parameter_events
  /robot/cmd_vel
  /rosout
  ```
  *What the output means:* `/robot/cmd_vel` is the topic your nodes created (`/chatter` also appears during Experiment 3), while `/parameter_events` and `/rosout` are built-in ROS 2 system topics.

- **Echo live topic data:**
  ```bash
  source ~/ros2_basics_ws/install/setup.bash
  ros2 topic echo /robot/cmd_vel       # or /chatter for Experiment 3
  ```
  *What this checks:* Subscribes from the terminal and prints every live message flowing through `/robot/cmd_vel` (press `Ctrl+C` to stop).

  *Expected Output:*
  ```text
  linear:
    x: 0.6983329620904937
    y: 0.0
    z: 0.0
  angular:
    x: 0.0
    y: 0.0
    z: -0.038653348288657456
  ---
  ```
  *What the output means:* You are seeing the raw `Twist` numbers inside each message—`linear.x` is forward speed, `angular.z` is turning speed, and `---` marks the end of one message before the next arrives.

- **Inspect topic publisher/subscriber count:**
  ```bash
  source ~/ros2_basics_ws/install/setup.bash
  ros2 topic info /robot/cmd_vel
  ```
  *What this checks:* Shows the message type used on `/robot/cmd_vel` and how many nodes are publishing or subscribing to it.

  *Expected Output:*
  ```text
  Type: geometry_msgs/msg/Twist
  Publisher count: 1
  Subscription count: 1
  ```
  *What the output means:* Both numbers being `1` confirms one publisher and one subscriber are connected and using the matching `geometry_msgs/msg/Twist` message format.

- **Measure publishing frequency:**
  ```bash
  source ~/ros2_basics_ws/install/setup.bash
  ros2 topic hz /robot/cmd_vel
  ```
  *What this checks:* Measures how many messages per second (Hz) are arriving on `/robot/cmd_vel` (press `Ctrl+C` after a few seconds).

  *Expected Output:*
  ```text
  average rate: 4.999
  	min: 0.200s max: 0.200s std dev: 0.00014s window: 6
  ```
  *What the output means:* `average rate: 4.999` (~5.0 messages per second, or one every `0.200s`) confirms the publisher is running right at its 5 Hz target speed.

---

## ⚠️ Common Beginner Pitfalls & Troubleshooting

| Symptom | Cause | Solution |
| :--- | :--- | :--- |
| **`Subscriber receives no data`** | Topic name mismatch or publisher not running | Compare `ros2 topic list` with `ros2 topic info /robot/cmd_vel`. Ensure leading `/` is consistent. |
| **`Message type incompatible`** | Publisher and subscriber use different message definitions | Verify topic type with `ros2 topic type /robot/cmd_vel` (`geometry_msgs/msg/Twist`). |

---

## 💡 Practice Questions

### Question 1: Velocity Multiplexer & Safety Filter Nodes
1. How do you build a multiplexer node that subscribes to `/robot/nav_cmd_vel` (autonomous) and `/robot/teleop_cmd_vel` (manual), routing only the active command to `/robot/cmd_vel` based on `/robot/enable_autonomous`?
2. How do you build a safety filter node that subscribes to `/robot/cmd_vel`, clamps linear and angular velocities, and republishes safe commands to `/robot/safe_cmd_vel`?

### Question 2: Topic Introspection via CLI
How do you determine the publishing frequency and bandwidth of `/robot/cmd_vel` purely from the CLI?

> 💡 **Solutions & Run Commands:** See [solutions/README.md](solutions/README.md) for complete Python & C++ solution code, build steps, and verification commands.

---

## 🔄 Curriculum Flow: Transition to Lesson 03

```mermaid
flowchart LR
    L2["Lesson 02: Topics\n(Continuous Asynchronous Streaming)"] -->|Synchronous Request-Response| L3["Lesson 03: Services\n(Blocking Two-Way Transactions)"]
```

- ⬅️ **Previous Lesson:** [Lesson 01: Basics & Nodes](../ros2_learning_nodes/README.md)
- ➡️ **Next Lesson:** [Lesson 03: Services & Clients](../ros2_learning_services/README.md)
