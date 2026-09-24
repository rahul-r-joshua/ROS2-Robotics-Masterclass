# Lesson 06: ROS 2 Launch Files & Multi-Node Orchestration (Python & C++)

**Author:** Rahul Ramasamy  
- **GitHub:** [https://github.com/rahul-r-joshua](https://github.com/rahul-r-joshua)  
- **Portfolio:** [https://rahul-r-joshua.github.io/portfolio/](https://rahul-r-joshua.github.io/portfolio/)  
- **LinkedIn:** [https://www.linkedin.com/in/rahul-ramasamy-in/](https://www.linkedin.com/in/rahul-ramasamy-in/)  
- **Email:** rahul.r.joshua123@gmail.com  

<div align="center">
  <img src="../../assets/gifs/lesson06_launch_orchestration_hd.gif" alt="Lesson 06 Launch Orchestration Demonstration" width="100%"/>
</div>

---

## 🎯 Learning Objectives

By the end of this lesson, you will be able to:
1. Explain why manual multi-terminal execution is replaced by declarative **ROS 2 Launch Files**.
2. Structure a unified package (`ros2_learning_launch`) containing both **Python** and **C++** node executables.
3. Construct Python launch files using `launch` and `launch_ros.actions.Node`.
4. Orchestrate multi-node pipelines with parameter overrides, topic remapping (`remappings=[...]`), and isolated namespaces (`namespace='...'`).
5. Launch hybrid systems combining Python and C++ nodes in a single launch file (`hybrid_demo.launch.py`).
6. Group multi-robot subsystems cleanly using `GroupAction` and `PushRosNamespace`.
7. Introspect launched topologies using `ros2 node list`, `ros2 topic list`, and `rqt_graph`.

---

## 🧠 Concepts

- **Launch File (`*.launch.py`):** A Python script returning a `LaunchDescription` that manages lifecycle, arguments, configuration parameters, and startup sequence for multiple nodes.
- **Topic Remapping:** Dynamically redirecting topic names without altering node source code (e.g. mapping `sensor/raw_data` to `robot1/sensor/raw_data`).
- **Namespaces:** Prefixing all node and topic names to allow multiple identical node graphs (e.g., Robot A and Robot B) to run concurrently on the same DDS network without collisions.
- **Launch Arguments (`DeclareLaunchArgument`):** Dynamic runtime parameters passed at the CLI level (`ros2 launch ... param:=value`).
- **Hybrid Launching:** Launching Python-based nodes alongside compiled C++ binaries seamlessly.

---

## 🏗️ Architecture Diagrams

### Sensor Processing Pipeline
```mermaid
flowchart LR
    Pub["SensorPublisher (Python / C++)<br/>(sonar_range)"] -->|"sensor/raw_data"| Proc["DataProcessor (Python / C++)<br/>(5-pt Moving Average)"]
    Proc -->|"sensor/filtered_data"| Mon["SystemMonitor (Python / C++)<br/>(Proximity Alert)"]
```

---

## 📁 Stage 1: Prerequisite Verification

Ensure ROS 2 Humble is sourced and launch dependencies are available:

```bash
source /opt/ros/humble/setup.bash
ros2 pkg prefix ros2launch
```

---

## 📁 Stage 2: Package Creation & Directory Setup

Create the unified package inside `~/ros2_basics_ws/src`:

```bash
mkdir -p ~/ros2_basics_ws/src
cd ~/ros2_basics_ws/src
ros2 pkg create --build-type ament_cmake ros2_learning_launch --dependencies rclcpp rclpy std_msgs ros2launch
```

Create required subdirectories:

```bash
cd ~/ros2_basics_ws/src/ros2_learning_launch
mkdir -p src
mkdir -p ros2_learning_launch
mkdir -p launch
mkdir -p solutions
touch ros2_learning_launch/__init__.py
```

### Target File Inventory
```
ros2_learning_launch/
├── CMakeLists.txt
├── package.xml
├── README.md
├── launch/
│   ├── demo.launch.py
│   ├── namespaced.launch.py
│   ├── remapped.launch.py
│   └── hybrid_demo.launch.py
├── include/
│   └── ros2_learning_launch/
│       ├── sensor_publisher.hpp
│       ├── data_processor.hpp
│       └── system_monitor.hpp
├── ros2_learning_launch/
│   ├── __init__.py
│   ├── sensor_publisher.py
│   ├── data_processor.py
│   └── system_monitor.py
├── src/
│   ├── sensor_publisher.cpp
│   ├── data_processor.cpp
│   └── system_monitor.cpp
└── solutions/
    ├── README.md
    └── multi_robot_group.launch.py

```

---

## 💻 Stage 3: Source Code Implementation

---

### Step 3.1: Python Sensor Publisher (`ros2_learning_launch/sensor_publisher.py`)

Create the file:
```bash
touch ~/ros2_basics_ws/src/ros2_learning_launch/ros2_learning_launch/sensor_publisher.py
chmod +x ~/ros2_basics_ws/src/ros2_learning_launch/ros2_learning_launch/sensor_publisher.py
gedit ~/ros2_basics_ws/src/ros2_learning_launch/ros2_learning_launch/sensor_publisher.py &
```

Paste the complete code:
```python
#!/usr/bin/env python3
"""
Lesson 06: Sensor Publisher Node (Python)
Author: Rahul Ramasamy
"""

import random
import rclpy
from rclpy.executors import ExternalShutdownException
from rclpy.node import Node
from std_msgs.msg import Float32


class SensorPublisher(Node):
    def __init__(self):
        super().__init__('sensor_publisher')
        self.declare_parameter('publish_rate', 2.0)
        self.declare_parameter('sensor_name', 'sonar_range')

        rate = self.get_parameter('publish_rate').value
        self.sensor_name = self.get_parameter('sensor_name').value

        self.publisher_ = self.create_publisher(Float32, 'sensor/raw_data', 10)
        self.timer = self.create_timer(1.0 / rate, self._timer_callback)
        self.get_logger().info(f"SensorPublisher '{self.sensor_name}' (Python) on 'sensor/raw_data' at {rate} Hz")

    def _timer_callback(self):
        msg = Float32()
        msg.data = round(random.uniform(1.0, 5.0), 2)
        self.publisher_.publish(msg)
        self.get_logger().info(f"[{self.sensor_name}] Raw reading: {msg.data:.2f} m")


def main(args=None):
    rclpy.init(args=args)
    node = SensorPublisher()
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

### Step 3.2: C++ Sensor Publisher (`src/sensor_publisher.cpp`)

Create the file:
```bash
touch ~/ros2_basics_ws/src/ros2_learning_launch/src/sensor_publisher.cpp
gedit ~/ros2_basics_ws/src/ros2_learning_launch/src/sensor_publisher.cpp &
```

Paste the complete code:
```cpp
/**
 * @file sensor_publisher.cpp
 * @brief Lesson 06: Sensor Publisher Node in C++
 * @author Rahul Ramasamy
 */

#include <chrono>
#include <memory>
#include <random>
#include <string>
#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/float32.hpp"

class SensorPublisher : public rclcpp::Node
{
public:
  SensorPublisher()
  : Node("sensor_publisher"), gen_(rd_()), dist_(1.0f, 5.0f)
  {
    this->declare_parameter<double>("publish_rate", 2.0);
    this->declare_parameter<std::string>("sensor_name", "sonar_range");

    double rate = this->get_parameter("publish_rate").as_double();
    sensor_name_ = this->get_parameter("sensor_name").as_string();

    pub_ = this->create_publisher<std_msgs::msg::Float32>("sensor/raw_data", 10);

    auto period = std::chrono::duration<double>(1.0 / rate);
    timer_ = this->create_wall_timer(
      std::chrono::duration_cast<std::chrono::nanoseconds>(period),
      std::bind(&SensorPublisher::timer_callback, this));

    RCLCPP_INFO(this->get_logger(),
      "SensorPublisher '%s' (C++) publishing on 'sensor/raw_data' at %.1f Hz",
      sensor_name_.c_str(), rate);
  }

private:
  void timer_callback()
  {
    auto msg = std_msgs::msg::Float32();
    msg.data = std::round(dist_(gen_) * 100.0f) / 100.0f;
    pub_->publish(msg);
    RCLCPP_INFO(this->get_logger(), "[%s] Raw reading: %.2f m", sensor_name_.c_str(), msg.data);
  }

  std::string sensor_name_;
  rclcpp::Publisher<std_msgs::msg::Float32>::SharedPtr pub_;
  rclcpp::TimerBase::SharedPtr timer_;
  std::random_device rd_;
  std::mt19937 gen_;
  std::uniform_real_distribution<float> dist_;
};

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<SensorPublisher>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
```

---

### Step 3.3: Python Data Processor (`ros2_learning_launch/data_processor.py`)

Create the file:
```bash
touch ~/ros2_basics_ws/src/ros2_learning_launch/ros2_learning_launch/data_processor.py
chmod +x ~/ros2_basics_ws/src/ros2_learning_launch/ros2_learning_launch/data_processor.py
gedit ~/ros2_basics_ws/src/ros2_learning_launch/ros2_learning_launch/data_processor.py &
```

Paste the complete code:
```python
#!/usr/bin/env python3
"""
Lesson 06: Data Processor Node (Python)
Author: Rahul Ramasamy
"""

import rclpy
from rclpy.executors import ExternalShutdownException
from rclpy.node import Node
from std_msgs.msg import Float32


class DataProcessor(Node):
    def __init__(self):
        super().__init__('data_processor')
        self.sub = self.create_subscription(Float32, 'sensor/raw_data', self._process_callback, 10)
        self.pub = self.create_publisher(Float32, 'sensor/filtered_data', 10)
        self.history = []
        self.get_logger().info("DataProcessor active (Python). Filtering 'sensor/raw_data' -> 'sensor/filtered_data'")

    def _process_callback(self, msg: Float32):
        self.history.append(msg.data)
        if len(self.history) > 5:
            self.history.pop(0)

        avg_val = sum(self.history) / len(self.history)
        out_msg = Float32()
        out_msg.data = round(avg_val, 2)
        self.pub.publish(out_msg)
        self.get_logger().info(f"Processed: Raw={msg.data:.2f} m | 5-pt Moving Average={out_msg.data:.2f} m")


def main(args=None):
    rclpy.init(args=args)
    node = DataProcessor()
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

### Step 3.4: C++ Data Processor (`src/data_processor.cpp`)

Create the file:
```bash
touch ~/ros2_basics_ws/src/ros2_learning_launch/src/data_processor.cpp
gedit ~/ros2_basics_ws/src/ros2_learning_launch/src/data_processor.cpp &
```

Paste the complete code:
```cpp
/**
 * @file data_processor.cpp
 * @brief Lesson 06: Data Processor Node in C++
 * @author Rahul Ramasamy
 */

#include <cmath>
#include <deque>
#include <memory>
#include <numeric>
#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/float32.hpp"

class DataProcessor : public rclcpp::Node
{
public:
  DataProcessor()
  : Node("data_processor")
  {
    sub_ = this->create_subscription<std_msgs::msg::Float32>(
      "sensor/raw_data", 10,
      std::bind(&DataProcessor::process_callback, this, std::placeholders::_1));

    pub_ = this->create_publisher<std_msgs::msg::Float32>("sensor/filtered_data", 10);

    RCLCPP_INFO(this->get_logger(),
      "DataProcessor active (C++). Filtering 'sensor/raw_data' -> 'sensor/filtered_data'");
  }

private:
  void process_callback(const std_msgs::msg::Float32::SharedPtr msg)
  {
    history_.push_back(msg->data);
    if (history_.size() > 5) {
      history_.pop_front();
    }

    float sum = std::accumulate(history_.begin(), history_.end(), 0.0f);
    float avg = sum / history_.size();

    auto out_msg = std_msgs::msg::Float32();
    out_msg.data = std::round(avg * 100.0f) / 100.0f;
    pub_->publish(out_msg);

    RCLCPP_INFO(this->get_logger(),
      "Processed: Raw=%.2f m | 5-pt Moving Average=%.2f m", msg->data, out_msg.data);
  }

  rclcpp::Subscription<std_msgs::msg::Float32>::SharedPtr sub_;
  rclcpp::Publisher<std_msgs::msg::Float32>::SharedPtr pub_;
  std::deque<float> history_;
};

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<DataProcessor>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
```

---

### Step 3.5: Python System Monitor (`ros2_learning_launch/system_monitor.py`)

Create the file:
```bash
touch ~/ros2_basics_ws/src/ros2_learning_launch/ros2_learning_launch/system_monitor.py
chmod +x ~/ros2_basics_ws/src/ros2_learning_launch/ros2_learning_launch/system_monitor.py
gedit ~/ros2_basics_ws/src/ros2_learning_launch/ros2_learning_launch/system_monitor.py &
```

Paste the complete code:
```python
#!/usr/bin/env python3
"""
Lesson 06: System Monitor Node (Python)
Author: Rahul Ramasamy
"""

import rclpy
from rclpy.executors import ExternalShutdownException
from rclpy.node import Node
from std_msgs.msg import Float32


class SystemMonitor(Node):
    def __init__(self):
        super().__init__('system_monitor')
        self.sub = self.create_subscription(Float32, 'sensor/filtered_data', self._monitor_callback, 10)
        self.get_logger().info("SystemMonitor listening to 'sensor/filtered_data' (Python)...")

    def _monitor_callback(self, msg: Float32):
        if msg.data < 1.5:
            self.get_logger().warn(f"PROXIMITY ALERT! Object close at {msg.data:.2f} m!")
        else:
            self.get_logger().info(f"[MONITOR] Clearance safe: {msg.data:.2f} m")


def main(args=None):
    rclpy.init(args=args)
    node = SystemMonitor()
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

### Step 3.6: C++ System Monitor (`src/system_monitor.cpp`)

Create the file:
```bash
touch ~/ros2_basics_ws/src/ros2_learning_launch/src/system_monitor.cpp
gedit ~/ros2_basics_ws/src/ros2_learning_launch/src/system_monitor.cpp &
```

Paste the complete code:
```cpp
/**
 * @file system_monitor.cpp
 * @brief Lesson 06: System Monitor Node in C++
 * @author Rahul Ramasamy
 */

#include <memory>
#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/float32.hpp"

class SystemMonitor : public rclcpp::Node
{
public:
  SystemMonitor()
  : Node("system_monitor")
  {
    sub_ = this->create_subscription<std_msgs::msg::Float32>(
      "sensor/filtered_data", 10,
      std::bind(&SystemMonitor::monitor_callback, this, std::placeholders::_1));

    RCLCPP_INFO(this->get_logger(),
      "SystemMonitor listening to 'sensor/filtered_data' for safety diagnostics (C++)...");
  }

private:
  void monitor_callback(const std_msgs::msg::Float32::SharedPtr msg)
  {
    if (msg->data < 1.5f) {
      RCLCPP_WARN(this->get_logger(), "PROXIMITY ALERT! Object close at %.2f m!", msg->data);
    } else {
      RCLCPP_INFO(this->get_logger(), "[MONITOR] Clearance safe: %.2f m", msg->data);
    }
  }

  rclcpp::Subscription<std_msgs::msg::Float32>::SharedPtr sub_;
};

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<SystemMonitor>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
```

---

### Step 3.7: Standard Launch File (`launch/demo.launch.py`)

Create the primary system launch file:
```bash
touch ~/ros2_basics_ws/src/ros2_learning_launch/launch/demo.launch.py
chmod +x ~/ros2_basics_ws/src/ros2_learning_launch/launch/demo.launch.py
gedit ~/ros2_basics_ws/src/ros2_learning_launch/launch/demo.launch.py &
```

Paste the content:
```python
from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, EmitEvent, LogInfo, RegisterEventHandler
from launch.event_handlers import OnProcessExit
from launch.events import Shutdown
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node


def generate_launch_description():
    # Declare launch arguments configurable from CLI
    publish_rate_arg = DeclareLaunchArgument(
        'publish_rate',
        default_value='2.0',
        description='Sensor publishing frequency in Hertz.'
    )
    robot_name_arg = DeclareLaunchArgument(
        'robot_name',
        default_value='pioneer_bot',
        description='Robot identifier.'
    )
    use_sim_time_arg = DeclareLaunchArgument(
        'use_sim_time',
        default_value='false',
        description='Use simulation clock if true.'
    )

    publish_rate = LaunchConfiguration('publish_rate')
    robot_name = LaunchConfiguration('robot_name')
    use_sim_time = LaunchConfiguration('use_sim_time')

    sensor_publisher_node = Node(
        package='ros2_learning_launch',
        executable='sensor_publisher',
        name='sensor_publisher',
        output='screen',
        parameters=[{
            'publish_rate': publish_rate,
            'sensor_name': robot_name,
            'use_sim_time': use_sim_time
        }]
    )

    data_processor_node = Node(
        package='ros2_learning_launch',
        executable='data_processor',
        name='data_processor',
        output='screen',
        parameters=[{'use_sim_time': use_sim_time}]
    )

    system_monitor_node = Node(
        package='ros2_learning_launch',
        executable='system_monitor',
        name='system_monitor',
        output='screen',
        parameters=[{'use_sim_time': use_sim_time}]
    )

    # Clean shutdown of entire launch tree if primary sensor publisher exits
    shutdown_on_sensor_exit = RegisterEventHandler(
        event_handler=OnProcessExit(
            target_action=sensor_publisher_node,
            on_exit=[
                LogInfo(msg='[LAUNCH] sensor_publisher has terminated. Shutting down entire launch system...'),
                EmitEvent(event=Shutdown(reason='sensor_publisher exited'))
            ]
        )
    )

    return LaunchDescription([
        publish_rate_arg,
        robot_name_arg,
        use_sim_time_arg,
        LogInfo(msg=['Launching Robot System: ', robot_name]),
        sensor_publisher_node,
        data_processor_node,
        system_monitor_node,
        shutdown_on_sensor_exit,
    ])
```

---

### Step 3.8: Namespaced Launch File (`launch/namespaced.launch.py`)

Create the multi-robot namespace launcher:
```bash
touch ~/ros2_basics_ws/src/ros2_learning_launch/launch/namespaced.launch.py
chmod +x ~/ros2_basics_ws/src/ros2_learning_launch/launch/namespaced.launch.py
gedit ~/ros2_basics_ws/src/ros2_learning_launch/launch/namespaced.launch.py &
```

Paste the content:
```python
from launch import LaunchDescription
from launch.actions import GroupAction
from launch_ros.actions import PushRosNamespace, Node


def generate_launch_description():
    """Demonstrates launching two isolated robot instances using namespaces."""
    return LaunchDescription([
        # Robot Alpha Namespace
        GroupAction(
            actions=[
                PushRosNamespace('robot_alpha'),
                Node(
                    package='ros2_learning_launch',
                    executable='sensor_publisher',
                    name='sensor_pub',
                    output='screen'
                ),
                Node(
                    package='ros2_learning_launch',
                    executable='system_monitor',
                    name='sys_mon',
                    output='screen'
                ),
            ]
        ),
        # Robot Beta Namespace
        GroupAction(
            actions=[
                PushRosNamespace('robot_beta'),
                Node(
                    package='ros2_learning_launch',
                    executable='sensor_publisher',
                    name='sensor_pub',
                    output='screen'
                ),
                Node(
                    package='ros2_learning_launch',
                    executable='system_monitor',
                    name='sys_mon',
                    output='screen'
                ),
            ]
        ),
    ])
```

---

### Step 3.9: Remapped Launch File (`launch/remapped.launch.py`)

Create the topic remapped launcher:
```bash
touch ~/ros2_basics_ws/src/ros2_learning_launch/launch/remapped.launch.py
chmod +x ~/ros2_basics_ws/src/ros2_learning_launch/launch/remapped.launch.py
gedit ~/ros2_basics_ws/src/ros2_learning_launch/launch/remapped.launch.py &
```

Paste the content:
```python
from launch import LaunchDescription
from launch_ros.actions import Node


def generate_launch_description():
    """Demonstrates topic remapping from 'sensor/raw_data' to 'training_robot/sonar'."""
    return LaunchDescription([
        Node(
            package='ros2_learning_launch',
            executable='sensor_publisher',
            name='remapped_sensor_publisher',
            output='screen',
            remappings=[
                ('sensor/raw_data', 'training_robot/sonar')
            ]
        ),
        Node(
            package='ros2_learning_launch',
            executable='data_processor',
            name='remapped_data_processor',
            output='screen',
            remappings=[
                ('sensor/raw_data', 'training_robot/sonar'),
                ('sensor/filtered_data', 'training_robot/filtered_sonar')
            ]
        ),
    ])
```

---

### Step 3.10: Hybrid Launch File (`launch/hybrid_demo.launch.py`)

Create the hybrid Python and C++ node launcher:
```bash
touch ~/ros2_basics_ws/src/ros2_learning_launch/launch/hybrid_demo.launch.py
chmod +x ~/ros2_basics_ws/src/ros2_learning_launch/launch/hybrid_demo.launch.py
gedit ~/ros2_basics_ws/src/ros2_learning_launch/launch/hybrid_demo.launch.py &
```

Paste the content:
```python
from launch import LaunchDescription
from launch_ros.actions import Node


def generate_launch_description():
    """Launch a hybrid Python and C++ data pipeline."""
    return LaunchDescription([
        # Python sensor publisher
        Node(
            package='ros2_learning_launch',
            executable='sensor_publisher_py',
            name='sensor_publisher',
            parameters=[{'sensor_name': 'hybrid_sonar', 'publish_rate': 2.0}],
            output='screen'
        ),
        # C++ data processor
        Node(
            package='ros2_learning_launch',
            executable='data_processor_cpp',
            name='data_processor',
            output='screen'
        ),
        # C++ system monitor
        Node(
            package='ros2_learning_launch',
            executable='system_monitor_cpp',
            name='system_monitor',
            output='screen'
        ),
    ])
```

---

## ⚙️ Stage 4: Package Metadata & Build Configuration

### Step 4.1: `package.xml`
Create/edit `package.xml`:
```bash
gedit ~/ros2_basics_ws/src/ros2_learning_launch/package.xml &
```

Paste the complete content:
```xml
<?xml version="1.0"?>
<?xml-model href="http://download.ros.org/schema/package_format3.xsd" schematypens="http://www.w3.org/2001/XMLSchema"?>
<package format="3">
  <name>ros2_learning_launch</name>
  <version>1.0.0</version>
  <description>Lesson 06: ROS 2 Launch Files, Architecture, Multi-Node Orchestration, Remapping, and Namespaces (Python &amp; C++)</description>
  <maintainer email="rahul.r.joshua123@gmail.com">Rahul Ramasamy</maintainer>
  <license>MIT</license>
  <author email="rahul.r.joshua123@gmail.com">Rahul Ramasamy</author>

  <buildtool_depend>ament_cmake</buildtool_depend>
  <buildtool_depend>ament_cmake_python</buildtool_depend>

  <depend>rclcpp</depend>
  <depend>rclpy</depend>
  <depend>std_msgs</depend>
  <depend>ros2launch</depend>

  <export>
    <build_type>ament_cmake</build_type>
  </export>
</package>
```

---

### Step 4.2: `CMakeLists.txt`
Create/edit `CMakeLists.txt`:
```bash
gedit ~/ros2_basics_ws/src/ros2_learning_launch/CMakeLists.txt &
```

Paste the complete content:
```cmake
cmake_minimum_required(VERSION 3.8)
project(ros2_learning_launch)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(ament_cmake_python REQUIRED)
find_package(rclcpp REQUIRED)
find_package(rclpy REQUIRED)
find_package(std_msgs REQUIRED)

include_directories(include)

# Install Python package module
ament_python_install_package(${PROJECT_NAME})

# Install Python executables
install(PROGRAMS
  ${PROJECT_NAME}/sensor_publisher.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME sensor_publisher
)
install(PROGRAMS
  ${PROJECT_NAME}/sensor_publisher.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME sensor_publisher_py
)

install(PROGRAMS
  ${PROJECT_NAME}/data_processor.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME data_processor
)
install(PROGRAMS
  ${PROJECT_NAME}/data_processor.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME data_processor_py
)

install(PROGRAMS
  ${PROJECT_NAME}/system_monitor.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME system_monitor
)
install(PROGRAMS
  ${PROJECT_NAME}/system_monitor.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME system_monitor_py
)

# C++ Executables
add_executable(sensor_publisher_cpp src/sensor_publisher.cpp)
ament_target_dependencies(sensor_publisher_cpp rclcpp std_msgs)

add_executable(data_processor_cpp src/data_processor.cpp)
ament_target_dependencies(data_processor_cpp rclcpp std_msgs)

add_executable(system_monitor_cpp src/system_monitor.cpp)
ament_target_dependencies(system_monitor_cpp rclcpp std_msgs)

# Install C++ executables
install(TARGETS
  sensor_publisher_cpp
  data_processor_cpp
  system_monitor_cpp
  DESTINATION lib/${PROJECT_NAME}
)

# Install launch and solutions directories
install(DIRECTORY
  launch
  solutions
  DESTINATION share/${PROJECT_NAME}
)

install(DIRECTORY include/
  DESTINATION include
)

ament_package()
```

---

## 🔨 Stage 5: Building the Workspace

Build the unified package:

```bash
cd ~/ros2_basics_ws
colcon build --symlink-install --packages-select ros2_learning_launch
source install/setup.bash
```

Verify registered executables:
```bash
ros2 pkg executables ros2_learning_launch
```

---

## 🚀 Stage 6: Running & Orchestrating Nodes

### Scenario A: Standard Multi-Node Pipeline (`demo.launch.py`)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 launch ros2_learning_launch demo.launch.py
```
> **Process Lifecycle & Coordinated Shutdown:**  
> `demo.launch.py` registers an `OnProcessExit` event handler on `sensor_publisher`. When `sensor_publisher` finishes or is terminated, the launch system emits a `Shutdown` event that cleanly shuts down `data_processor` and `system_monitor`. This guarantees that downstream dependent nodes do not hang indefinitely in a stale state once the primary sensor publisher exits.

### Scenario B: Namespaced Pipeline (`namespaced.launch.py`)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 launch ros2_learning_launch namespaced.launch.py
```

### Scenario C: Topic Remapped Pipeline (`remapped.launch.py`)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 launch ros2_learning_launch remapped.launch.py
```

### Scenario D: Hybrid Python & C++ Pipeline (`hybrid_demo.launch.py`)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 launch ros2_learning_launch hybrid_demo.launch.py
```

---

## ❓ Stage 7: Questions & Challenge Exercises

### Conceptual Review Questions
1. **What is the advantage of using Python for launch files instead of XML?**
   - *Answer:* Python launch files provide programmatic expressiveness, conditional branching, filesystem path resolution, loops, and mathematical computation that static XML/YAML formats cannot achieve alone.
2. **What does topic remapping do?**
   - *Answer:* Remapping alters the published or subscribed topic name at launch time (e.g. from `sensor/raw_data` to `fleet/robot1/sensor/raw_data`), allowing identical modular nodes to be integrated into diverse architectural pipelines without code changes.
3. **How does `PushRosNamespace` isolate nodes?**
   - *Answer:* It applies a namespace prefix (e.g. `/robot1`) to every node, topic, service, and parameter within its group scope, preventing topic collision between multiple instances of the same robot software stack.

### Challenge: Multi-Robot Fleet Grouping
Create `multi_robot_group.launch.py` to instantiate two independent robot fleets (`/robot1` and `/robot2`), each running a sensor publisher and data processor under isolated namespaces.

---

## 💡 Stage 8: Challenge Solution Reference

The multi-robot fleet launch file is provided at `solutions/multi_robot_group.launch.py`.

Run it:
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 launch ros2_learning_launch multi_robot_group.launch.py
```

Inspect the isolated namespaces:

#### List Active Namespaced Nodes:
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 node list
```

#### List Active Namespaced Topics:
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 topic list
```

You will see:
```
/robot1/sensor_publisher
/robot1/data_processor
/robot2/sensor_publisher
/robot2/data_processor

/robot1/sensor/raw_data
/robot1/sensor/filtered_data
/robot2/sensor/raw_data
/robot2/sensor/filtered_data
```

For complete documentation, see [solutions/README.md](solutions/README.md).

---

## 🛠️ Stage 9: Troubleshooting Guide

| Issue | Cause | Resolution |
|---|---|---|
| `Package 'ros2_learning_launch' not found` | Workspace not sourced after build. | Run `source ~/ros2_basics_ws/install/setup.bash`. |
| Launch file cannot find config or child launch file | Hardcoded relative path used. | Use `get_package_share_directory('ros2_learning_launch')` to resolve installation paths. |
| Topics collision between multiple robots | Missing namespace scoping. | Wrap node definitions inside `GroupAction([PushRosNamespace('robotX'), ...])`. |
| Launch file syntax error | Invalid Python syntax or missing import. | Verify `from launch import LaunchDescription` and `from launch_ros.actions import Node`. |

---

## 🔄 Stage 10: Curriculum Flow: Transition to Lesson 07

```mermaid
flowchart LR
    L6["Lesson 06: Launch Files\n(Process Orchestration & Namespaces)"] -->|Spatial Coordinate Frames| L7["Lesson 07: TF2 & URDF\n(Spatial Transforms & Kinematic Trees)"]
```

> **Why Spatial Transforms & TF2?** Robots live in 3D physical space. Sensors, wheels, and camera optical frames all have distinct geometric coordinates that change as the robot moves.
>
> In **Lesson 07**, you will learn **ROS 2 TF2 & URDF**—broadcasting static and dynamic frames, computing coordinate transformations, and visualizing robot kinematics in RViz2!

- ⬅️ **Previous Lesson:** [Lesson 05: Dynamic Parameters & YAML](../ros2_learning_parameters/README.md)
- ➡️ **Next Lesson:** [Lesson 07: SimpleBot URDF & TF2 Transforms](../ros2_learning_tf2/README.md)
