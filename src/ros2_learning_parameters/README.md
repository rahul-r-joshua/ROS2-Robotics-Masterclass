# Lesson 05: ROS 2 Parameters & Dynamic Reconfiguration (Python & C++)

**Author:** Rahul Ramasamy  
- **GitHub:** [https://github.com/rahul-r-joshua](https://github.com/rahul-r-joshua)  
- **Portfolio:** [https://rahul-r-joshua.github.io/portfolio/](https://rahul-r-joshua.github.io/portfolio/)  
- **LinkedIn:** [https://www.linkedin.com/in/rahul-ramasamy-in/](https://www.linkedin.com/in/rahul-ramasamy-in/)  
- **Email:** rahul.r.joshua123@gmail.com  

<div align="center">
  <img src="../../assets/gifs/lesson05_parameters_dynamic_hd.gif" alt="Lesson 05 Dynamic Parameters Demonstration" width="100%"/>
</div>

---

## 🎯 Learning Objectives

By the end of this lesson, you will be able to:
1. Explain how ROS 2 parameters function as node-scoped configuration variables.
2. Structure a unified package (`ros2_learning_parameters`) supporting both **Python (`rclpy`)** and **C++ (`rclcpp`)**.
3. Declare parameters with type specifications, default values, and introspection descriptors (`ParameterDescriptor`).
4. Read runtime parameter values dynamically within active control loops.
5. Implement dynamic parameter validation callbacks (`add_on_set_parameters_callback`) that reject invalid out-of-range configurations.
6. Reconfigure nodes at launch time using YAML configuration files and CLI override arguments (`--ros-args -p`).
7. Use ROS 2 CLI tools (`ros2 param list`, `ros2 param get`, `ros2 param set`, `ros2 param dump`) for runtime introspection.

---

## 🧠 Concepts

- **Parameter:** A configuration value associated with a specific node. Unlike topics, parameters represent persistent state rather than streaming data.
- **Parameter Descriptor:** Metadata attached to a parameter providing human-readable descriptions, read-only flags, and numerical bounds.
- **Dynamic Reconfiguration:** The capability to change node parameters while the node is actively running without restarting the process.
- **Validation Callback:** A hook triggered prior to parameter modification that inspects proposed values, returns `SetParametersResult(successful=True/False)`, and updates node internals (e.g. recalculating timer frequencies).
- **YAML Configuration:** Structured configuration files loaded at launch to parameterize complex multi-node systems cleanly.

---

## 🏗️ Architecture Diagrams

### Parameter Lifecycle & Dynamic Reconfiguration
```mermaid
sequenceDiagram
    autonumber
    actor Learner as Terminal CLI / Launch File
    participant Node as ConfigurableRobotNode (Python / C++)
    
    Learner->>Node: ros2 param set /configurable_robot_node max_speed 2.5
    Note over Node: on_set_parameters_callback<br/>Check 0.1 <= max_speed <= 3.0
    alt Valid Parameter (2.5 m/s)
        Node-->>Learner: Set parameter successful
        Note over Node: Internal state updated to 2.5 m/s
    else Out of Range Parameter (5.0 m/s)
        Node-->>Learner: Setting parameter failed (Out of bounds)
        Note over Node: Value rejected; keeps previous valid value
    end
```

---

## 📁 Stage 1: Prerequisite Verification

Ensure ROS 2 Humble is sourced and standard interfaces are available:

```bash
source /opt/ros/humble/setup.bash
ros2 pkg prefix rcl_interfaces
```
*What this checks:* Loads ROS 2 Humble and checks where the built-in `rcl_interfaces` package is installed (needed for parameter descriptors and validation results).
*Expected Output:*
```text
/opt/ros/humble
```

---

## 📁 Stage 2: Package Creation & Directory Setup

Create the unified package inside `~/ros2_basics_ws/src`:

```bash
mkdir -p ~/ros2_basics_ws/src
cd ~/ros2_basics_ws/src
source /opt/ros/humble/setup.bash
ros2 pkg create --build-type ament_cmake ros2_learning_parameters --dependencies rclcpp rclpy rcl_interfaces
```
*What this runs:* Creates a brand-new ROS 2 package folder named `ros2_learning_parameters` with starter `package.xml`, `CMakeLists.txt`, `src/`, and `include/` directories.
*Expected Output:*
```text
going to create a new package
package name: ros2_learning_parameters
destination directory: /home/ajay/ros2_basics_ws/src
...
creating folder ./ros2_learning_parameters
creating ./ros2_learning_parameters/package.xml
creating ./ros2_learning_parameters/CMakeLists.txt
```

Create required subdirectories:

```bash
cd ~/ros2_basics_ws/src/ros2_learning_parameters
mkdir -p src
mkdir -p include/ros2_learning_parameters
mkdir -p ros2_learning_parameters
mkdir -p config
mkdir -p launch
mkdir -p solutions
touch ros2_learning_parameters/__init__.py
```

### Target File Inventory
```
ros2_learning_parameters/
├── CMakeLists.txt
├── package.xml
├── README.md
├── config/
│   └── robot_params.yaml
├── launch/
│   └── configurable_robot.launch.py
├── include/
│   └── ros2_learning_parameters/
│       ├── configurable_robot_node.hpp
│       └── strict_limits_node.hpp
├── ros2_learning_parameters/
│   ├── __init__.py
│   └── configurable_robot_node.py
├── src/
│   └── configurable_robot_node.cpp
└── solutions/
    ├── README.md
    ├── strict_limits_node.py
    └── strict_limits_node.cpp

```

---

## 💻 Stage 3: Source Code Implementation

---

### Step 3.1: Python Configurable Robot Node (`ros2_learning_parameters/configurable_robot_node.py`)

Create the file:
```bash
touch ~/ros2_basics_ws/src/ros2_learning_parameters/ros2_learning_parameters/configurable_robot_node.py
chmod +x ~/ros2_basics_ws/src/ros2_learning_parameters/ros2_learning_parameters/configurable_robot_node.py
gedit ~/ros2_basics_ws/src/ros2_learning_parameters/ros2_learning_parameters/configurable_robot_node.py &
```

Paste the complete code:
```python
#!/usr/bin/env python3
"""
Lesson 05: Configurable Robot Node
Demonstrates declaring parameters, descriptors, reading runtime parameters,
dynamic reconfiguration callbacks, and parameter change event handling.

Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
"""

import rclpy
from rclpy.executors import ExternalShutdownException
from rclpy.node import Node
from rcl_interfaces.msg import ParameterDescriptor, SetParametersResult, ParameterType


class ConfigurableRobotNode(Node):
    def __init__(self):
        super().__init__('configurable_robot_node')

        # 1. Parameter Descriptors for CLI introspection
        name_desc = ParameterDescriptor(
            type=ParameterType.PARAMETER_STRING,
            description="Human-readable identifier for the robot unit."
        )
        speed_desc = ParameterDescriptor(
            type=ParameterType.PARAMETER_DOUBLE,
            description="Maximum linear velocity limit in meters/second (0.1 to 3.0)."
        )
        rate_desc = ParameterDescriptor(
            type=ParameterType.PARAMETER_DOUBLE,
            description="Control update frequency in Hertz (0.5 to 20.0)."
        )
        enabled_desc = ParameterDescriptor(
            type=ParameterType.PARAMETER_BOOL,
            description="Master enable switch for robot operations."
        )

        # 2. Declare parameters with default values and descriptions
        self.declare_parameter('robot_name', 'apollo_rover', name_desc)
        self.declare_parameter('max_speed', 1.0, speed_desc)
        self.declare_parameter('update_rate', 2.0, rate_desc)
        self.declare_parameter('enabled', True, enabled_desc)

        # 3. Read active values into member variables
        self.robot_name = self.get_parameter('robot_name').get_parameter_value().string_value
        self.max_speed = self.get_parameter('max_speed').get_parameter_value().double_value
        self.update_rate = self.get_parameter('update_rate').get_parameter_value().double_value
        if self.update_rate < 0.5 or self.update_rate > 20.0:
            self.get_logger().warn(
                f"Initial update_rate {self.update_rate} out of bounds [0.5, 20.0]; falling back to 2.0 Hz."
            )
            self.update_rate = 2.0
        self.enabled = self.get_parameter('enabled').get_parameter_value().bool_value

        # 4. Register dynamic parameter validation callback
        self.add_on_set_parameters_callback(self._on_parameters_changed)

        # 5. Create loop timer based on update_rate
        self.timer = self.create_timer(1.0 / self.update_rate, self._loop_callback)

        self.get_logger().info("==================================================")
        self.get_logger().info("Configurable Robot Node started with parameters:")
        self.get_logger().info(f"  * robot_name  : {self.robot_name}")
        self.get_logger().info(f"  * max_speed   : {self.max_speed:.2f} m/s")
        self.get_logger().info(f"  * update_rate : {self.update_rate:.1f} Hz")
        self.get_logger().info(f"  * enabled     : {self.enabled}")
        self.get_logger().info("==================================================")

    def _loop_callback(self):
        if not self.enabled:
            self.get_logger().warn(f"[{self.robot_name}] Robot is currently DISABLED (enabled=False).")
            return

        self.get_logger().info(
            f"[{self.robot_name}] Operating nominal: Max speed limit = {self.max_speed:.2f} m/s "
            f"@ {self.update_rate:.1f} Hz"
        )

    def _on_parameters_changed(self, params):
        """Validate all parameters first, then apply atomically."""
        result = SetParametersResult()
        result.successful = True

        new_max_speed = None
        new_update_rate = None
        new_enabled = None
        new_robot_name = None

        for param in params:
            if param.name == 'max_speed':
                val = param.value
                if val < 0.1 or val > 3.0:
                    result.successful = False
                    result.reason = f"max_speed must be between 0.1 and 3.0 m/s (received {val})"
                    self.get_logger().error(result.reason)
                    return result
                new_max_speed = val
            elif param.name == 'update_rate':
                val = param.value
                if val < 0.5 or val > 20.0:
                    result.successful = False
                    result.reason = f"update_rate must be between 0.5 and 20.0 Hz (received {val})"
                    self.get_logger().error(result.reason)
                    return result
                new_update_rate = val
            elif param.name == 'enabled':
                new_enabled = param.value
            elif param.name == 'robot_name':
                new_robot_name = param.value

        if new_max_speed is not None:
            self.max_speed = new_max_speed
            self.get_logger().info(f"Dynamically updated max_speed to {self.max_speed:.2f} m/s")
        if new_update_rate is not None:
            self.update_rate = new_update_rate
            self.timer.cancel()
            self.timer = self.create_timer(1.0 / self.update_rate, self._loop_callback)
            self.get_logger().info(f"Dynamically adjusted update_rate to {self.update_rate:.1f} Hz")
        if new_enabled is not None:
            self.enabled = new_enabled
            state_str = "ENABLED" if self.enabled else "DISABLED"
            self.get_logger().warn(f"Robot master state switched to {state_str}")
        if new_robot_name is not None:
            self.robot_name = new_robot_name
            self.get_logger().info(f"Robot renamed to '{self.robot_name}'")

        return result


def main(args=None):
    rclpy.init(args=args)
    node = ConfigurableRobotNode()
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

### Step 3.2: C++ Configurable Robot Node (`include/` and `src/`)

#### Step 3.2.1: Header File (`include/ros2_learning_parameters/configurable_robot_node.hpp`)

Create the header file:
```bash
touch ~/ros2_basics_ws/src/ros2_learning_parameters/include/ros2_learning_parameters/configurable_robot_node.hpp
gedit ~/ros2_basics_ws/src/ros2_learning_parameters/include/ros2_learning_parameters/configurable_robot_node.hpp &
```

Paste the complete header code:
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
#include <vector>
#include "rclcpp/rclcpp.hpp"
#include "rcl_interfaces/msg/set_parameters_result.hpp"

namespace ros2_learning_parameters
{

class ConfigurableRobotNode : public rclcpp::Node
{
public:
  ConfigurableRobotNode();

private:
  void loop_callback();
  rcl_interfaces::msg::SetParametersResult on_parameters_changed(
    const std::vector<rclcpp::Parameter> & params);

  std::string robot_name_;
  double max_speed_;
  double update_rate_;
  bool enabled_;
  rclcpp::TimerBase::SharedPtr timer_;
  OnSetParametersCallbackHandle::SharedPtr param_callback_handle_;
};

}  // namespace ros2_learning_parameters
```

---

#### Step 3.2.2: Implementation File (`src/configurable_robot_node.cpp`)

Create the implementation file:
```bash
touch ~/ros2_basics_ws/src/ros2_learning_parameters/src/configurable_robot_node.cpp
gedit ~/ros2_basics_ws/src/ros2_learning_parameters/src/configurable_robot_node.cpp &
```

Paste the complete implementation code:
```cpp
/**
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#include "ros2_learning_parameters/configurable_robot_node.hpp"
#include "rcl_interfaces/msg/parameter_descriptor.hpp"

using namespace std::chrono_literals;

namespace ros2_learning_parameters
{

ConfigurableRobotNode::ConfigurableRobotNode()
: Node("configurable_robot_node")
{
  // 1. Parameter Descriptors
  rcl_interfaces::msg::ParameterDescriptor name_desc;
  name_desc.description = "Human-readable identifier for the robot unit.";

  rcl_interfaces::msg::ParameterDescriptor speed_desc;
  speed_desc.description = "Maximum linear velocity limit in meters/second (0.1 to 3.0).";

  rcl_interfaces::msg::ParameterDescriptor rate_desc;
  rate_desc.description = "Control update frequency in Hertz (0.5 to 20.0).";

  rcl_interfaces::msg::ParameterDescriptor enabled_desc;
  enabled_desc.description = "Master enable switch for robot operations.";

  // 2. Declare parameters with default values
  this->declare_parameter<std::string>("robot_name", "apollo_rover", name_desc);
  this->declare_parameter<double>("max_speed", 1.0, speed_desc);
  this->declare_parameter<double>("update_rate", 2.0, rate_desc);
  this->declare_parameter<bool>("enabled", true, enabled_desc);

  // 3. Read initial values
  robot_name_ = this->get_parameter("robot_name").as_string();
  max_speed_ = this->get_parameter("max_speed").as_double();
  update_rate_ = this->get_parameter("update_rate").as_double();
  if (update_rate_ < 0.5 || update_rate_ > 20.0) {
    RCLCPP_WARN(
      this->get_logger(),
      "Initial update_rate %.2f out of bounds [0.5, 20.0]; falling back to 2.0 Hz.",
      update_rate_);
    update_rate_ = 2.0;
  }
  enabled_ = this->get_parameter("enabled").as_bool();

  // 4. Register dynamic parameter validation callback
  param_callback_handle_ = this->add_on_set_parameters_callback(
    std::bind(&ConfigurableRobotNode::on_parameters_changed, this, std::placeholders::_1));

  // 5. Create loop timer
  auto period = std::chrono::duration<double>(1.0 / update_rate_);
  timer_ = this->create_wall_timer(
    std::chrono::duration_cast<std::chrono::nanoseconds>(period),
    std::bind(&ConfigurableRobotNode::loop_callback, this));

  RCLCPP_INFO(this->get_logger(), "==================================================");
  RCLCPP_INFO(this->get_logger(), "Configurable Robot Node started (C++):");
  RCLCPP_INFO(this->get_logger(), "  * robot_name  : %s", robot_name_.c_str());
  RCLCPP_INFO(this->get_logger(), "  * max_speed   : %.2f m/s", max_speed_);
  RCLCPP_INFO(this->get_logger(), "  * update_rate : %.1f Hz", update_rate_);
  RCLCPP_INFO(this->get_logger(), "  * enabled     : %s", enabled_ ? "true" : "false");
  RCLCPP_INFO(this->get_logger(), "==================================================");
}

void ConfigurableRobotNode::loop_callback()
{
  if (!enabled_) {
    RCLCPP_WARN(this->get_logger(), "[%s] Robot is currently DISABLED (enabled=false).", robot_name_.c_str());
    return;
  }
  RCLCPP_INFO(this->get_logger(),
    "[%s] Operating nominal: Max speed limit = %.2f m/s @ %.1f Hz",
    robot_name_.c_str(), max_speed_, update_rate_);
}

rcl_interfaces::msg::SetParametersResult ConfigurableRobotNode::on_parameters_changed(
  const std::vector<rclcpp::Parameter> & params)
{
  rcl_interfaces::msg::SetParametersResult result;
  result.successful = true;

  bool has_max_speed = false;
  double new_max_speed = max_speed_;
  bool has_update_rate = false;
  double new_update_rate = update_rate_;
  bool has_enabled = false;
  bool new_enabled = enabled_;
  bool has_robot_name = false;
  std::string new_robot_name = robot_name_;

  for (const auto & param : params) {
    if (param.get_name() == "max_speed") {
      double val = param.as_double();
      if (val < 0.1 || val > 3.0) {
        result.successful = false;
        result.reason = "max_speed must be between 0.1 and 3.0 m/s";
        RCLCPP_ERROR(this->get_logger(), "%s (received %.2f)", result.reason.c_str(), val);
        return result;
      }
      has_max_speed = true;
      new_max_speed = val;
    } else if (param.get_name() == "update_rate") {
      double val = param.as_double();
      if (val < 0.5 || val > 20.0) {
        result.successful = false;
        result.reason = "update_rate must be between 0.5 and 20.0 Hz";
        RCLCPP_ERROR(this->get_logger(), "%s (received %.1f)", result.reason.c_str(), val);
        return result;
      }
      has_update_rate = true;
      new_update_rate = val;
    } else if (param.get_name() == "enabled") {
      has_enabled = true;
      new_enabled = param.as_bool();
    } else if (param.get_name() == "robot_name") {
      has_robot_name = true;
      new_robot_name = param.as_string();
    }
  }

  if (has_max_speed) {
    max_speed_ = new_max_speed;
    RCLCPP_INFO(this->get_logger(), "Dynamically updated max_speed to %.2f m/s", max_speed_);
  }
  if (has_update_rate) {
    update_rate_ = new_update_rate;
    timer_->cancel();
    auto period = std::chrono::duration<double>(1.0 / update_rate_);
    timer_ = this->create_wall_timer(
      std::chrono::duration_cast<std::chrono::nanoseconds>(period),
      std::bind(&ConfigurableRobotNode::loop_callback, this));
    RCLCPP_INFO(this->get_logger(), "Dynamically adjusted update_rate to %.1f Hz", update_rate_);
  }
  if (has_enabled) {
    enabled_ = new_enabled;
    RCLCPP_WARN(this->get_logger(), "Robot master state switched to %s", enabled_ ? "ENABLED" : "DISABLED");
  }
  if (has_robot_name) {
    robot_name_ = new_robot_name;
    RCLCPP_INFO(this->get_logger(), "Robot renamed to '%s'", robot_name_.c_str());
  }
  return result;
}

}  // namespace ros2_learning_parameters

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<ros2_learning_parameters::ConfigurableRobotNode>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
```

---

### Step 3.3: Configuration File (`config/robot_params.yaml`)

Create the YAML parameter configuration:
```bash
touch ~/ros2_basics_ws/src/ros2_learning_parameters/config/robot_params.yaml
gedit ~/ros2_basics_ws/src/ros2_learning_parameters/config/robot_params.yaml &
```

Paste the content:
```yaml
# Author: Rahul Ramasamy
# Email: rahul.r.joshua123@gmail.com
# GitHub: https://github.com/rahul-r-joshua
# Portfolio: https://rahul-r-joshua.github.io/portfolio/

configurable_robot_node:
  ros__parameters:
    robot_name: "warehouse_bot_alpha"
    max_speed: 1.8
    update_rate: 4.0
    enabled: true
```

---

### Step 3.4: Launch File (`launch/configurable_robot.launch.py`)

Create the launch file:
```bash
touch ~/ros2_basics_ws/src/ros2_learning_parameters/launch/configurable_robot.launch.py
chmod +x ~/ros2_basics_ws/src/ros2_learning_parameters/launch/configurable_robot.launch.py
gedit ~/ros2_basics_ws/src/ros2_learning_parameters/launch/configurable_robot.launch.py &
```

Paste the content:
```python
"""
Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
"""

import os
from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch_ros.actions import Node


def generate_launch_description():
    pkg_share = get_package_share_directory('ros2_learning_parameters')
    param_file = os.path.join(pkg_share, 'config', 'robot_params.yaml')

    return LaunchDescription([
        # Launches the Python configurable robot node by default.
        # To launch the C++ version instead, change executable to 'configurable_robot_node_cpp'.
        Node(
            package='ros2_learning_parameters',
            executable='configurable_robot_node',  # Python node (or 'configurable_robot_node_cpp' for C++)
            name='configurable_robot_node',
            output='screen',
            parameters=[param_file]
        )
    ])
```

---

## ⚙️ Stage 4: Package Metadata & Build Configuration

### Step 4.1: `package.xml`
Create/edit `package.xml`:
```bash
gedit ~/ros2_basics_ws/src/ros2_learning_parameters/package.xml &
```

Paste the complete content:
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
  <name>ros2_learning_parameters</name>
  <version>1.0.0</version>
  <description>Lesson 05: ROS 2 Parameters, Descriptors, Dynamic Reconfiguration, and YAML Configurations (Python &amp; C++)</description>
  <maintainer email="rahul.r.joshua123@gmail.com">Rahul Ramasamy</maintainer>
  <license>MIT</license>
  <author email="rahul.r.joshua123@gmail.com">Rahul Ramasamy</author>

  <buildtool_depend>ament_cmake</buildtool_depend>
  <buildtool_depend>ament_cmake_python</buildtool_depend>

  <depend>rclcpp</depend>
  <depend>rclpy</depend>
  <depend>rcl_interfaces</depend>
  <exec_depend>ament_index_python</exec_depend>
  <exec_depend>launch</exec_depend>
  <exec_depend>launch_ros</exec_depend>

  <export>
    <build_type>ament_cmake</build_type>
  </export>
</package>
```

---

### Step 4.2: `CMakeLists.txt`
Create/edit `CMakeLists.txt`:
```bash
gedit ~/ros2_basics_ws/src/ros2_learning_parameters/CMakeLists.txt &
```

Paste the complete content:
```cmake
# Author: Rahul Ramasamy
# Email: rahul.r.joshua123@gmail.com
# GitHub: https://github.com/rahul-r-joshua
# Portfolio: https://rahul-r-joshua.github.io/portfolio/

cmake_minimum_required(VERSION 3.8)
project(ros2_learning_parameters)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(ament_cmake_python REQUIRED)
find_package(rclcpp REQUIRED)
find_package(rclpy REQUIRED)
find_package(rcl_interfaces REQUIRED)

include_directories(include)

# Install Python package module
ament_python_install_package(${PROJECT_NAME})

# Install Python executables
install(PROGRAMS
  ${PROJECT_NAME}/configurable_robot_node.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME configurable_robot_node
)
install(PROGRAMS
  ${PROJECT_NAME}/configurable_robot_node.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME configurable_robot_node_py
)

# Optional / Challenge Python executables (built automatically if solutions/ files are present)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/solutions/strict_limits_node.py")
  install(PROGRAMS
    solutions/strict_limits_node.py
    DESTINATION lib/${PROJECT_NAME}
    RENAME strict_limits_node
  )
  install(PROGRAMS
    solutions/strict_limits_node.py
    DESTINATION lib/${PROJECT_NAME}
    RENAME strict_limits_node_py
  )
endif()

# C++ Executables
add_executable(configurable_robot_node_cpp src/configurable_robot_node.cpp)
ament_target_dependencies(configurable_robot_node_cpp
  rclcpp
  rcl_interfaces
)

# Install core C++ executables
install(TARGETS
  configurable_robot_node_cpp
  DESTINATION lib/${PROJECT_NAME}
)

# Optional / Challenge C++ executable
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/solutions/strict_limits_node.cpp")
  add_executable(strict_limits_node_cpp solutions/strict_limits_node.cpp)
  ament_target_dependencies(strict_limits_node_cpp
    rclcpp
    rcl_interfaces
  )
  install(TARGETS
    strict_limits_node_cpp
    DESTINATION lib/${PROJECT_NAME}
  )
endif()

install(DIRECTORY include/
  DESTINATION include
)

# Install config and launch directories
install(DIRECTORY
  config
  launch
  DESTINATION share/${PROJECT_NAME}
)

ament_package()
```

---

## 🔨 Stage 5: Building the Workspace

Build the unified package:

```bash
cd ~/ros2_basics_ws
colcon build --symlink-install --packages-select ros2_learning_parameters
source install/setup.bash
```

Verify installed executables:
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 pkg executables ros2_learning_parameters
```
*What this checks:* Lists every Python and C++ program that ROS 2 can run from the `ros2_learning_parameters` package after building.
*Expected Output:*
```text
ros2_learning_parameters configurable_robot_node
ros2_learning_parameters configurable_robot_node_cpp
ros2_learning_parameters configurable_robot_node_py
ros2_learning_parameters strict_limits_node
ros2_learning_parameters strict_limits_node_cpp
ros2_learning_parameters strict_limits_node_py
```

---

## 🚀 Stage 6: Running & Verifying Nodes

### Scenario A: Running Python Node
**Terminal 1:**
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_parameters configurable_robot_node_py
```
*What this runs:* Starts the Python robot node with default settings (`apollo_rover`, `1.00 m/s`, `2.0 Hz`, `enabled=True`) and prints its status twice per second until you press `Ctrl+C`.
*Expected Output:*
```text
[INFO] [configurable_robot_node]: ==================================================
[INFO] [configurable_robot_node]: Configurable Robot Node started with parameters:
[INFO] [configurable_robot_node]:   * robot_name  : apollo_rover
[INFO] [configurable_robot_node]:   * max_speed   : 1.00 m/s
[INFO] [configurable_robot_node]:   * update_rate : 2.0 Hz
[INFO] [configurable_robot_node]:   * enabled     : True
[INFO] [configurable_robot_node]: ==================================================
[INFO] [configurable_robot_node]: [apollo_rover] Operating nominal: Max speed limit = 1.00 m/s @ 2.0 Hz
```

### Scenario B: Running C++ Node

> [!CAUTION]
> **Stop Scenario A First (Same Node Name)**
>
> Both `configurable_robot_node_py` and `configurable_robot_node_cpp` register as `/configurable_robot_node`. Press `Ctrl+C` in Terminal 1 to stop the Python node before starting the C++ node, otherwise both will share the same graph name and `ros2 param` calls will behave unpredictably.

**Terminal 1:**
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_parameters configurable_robot_node_cpp
```
*What this runs:* Starts the compiled C++ version of the same robot node with identical default parameters (`apollo_rover`, `1.00 m/s`, `2.0 Hz`).
*Expected Output:*
```text
[INFO] [configurable_robot_node]: ==================================================
[INFO] [configurable_robot_node]: Configurable Robot Node started (C++):
[INFO] [configurable_robot_node]:   * robot_name  : apollo_rover
[INFO] [configurable_robot_node]:   * max_speed   : 1.00 m/s
[INFO] [configurable_robot_node]:   * update_rate : 2.0 Hz
[INFO] [configurable_robot_node]:   * enabled     : true
[INFO] [configurable_robot_node]: ==================================================
[INFO] [configurable_robot_node]: [apollo_rover] Operating nominal: Max speed limit = 1.00 m/s @ 2.0 Hz
```

### Scenario C: Dynamic Reconfiguration & Introspection via CLI

> [!IMPORTANT]
> **Node Graph Name vs. Executable Binary Name**
>
> In ROS 2, `ros2 param` commands target the **Node Name** on the computation graph (`/configurable_robot_node`), **not** the executable binary name (`configurable_robot_node_cpp` or `configurable_robot_node_py`).
> Both Python and C++ implementations register with the graph name `/configurable_robot_node`. Therefore, all parameter commands below are 100% identical and cross-language compatible whether you started the Python or C++ node in Terminal 1.
> If you run `ros2 param get /configurable_robot_node_cpp ...`, ROS 2 will return `Node not found`.

In **Terminal 2**, query and modify parameters dynamically:

#### 1. List All Active Parameters
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 param list
```
*What this checks:* Lists every active node and all parameter names currently stored on that node (including your 4 custom parameters plus ROS 2's built-in QoS/sim-time parameters).
*Expected Output:*
```text
/configurable_robot_node:
  enabled
  max_speed
  qos_overrides./parameter_events.publisher.depth
  qos_overrides./parameter_events.publisher.durability
  qos_overrides./parameter_events.publisher.history
  qos_overrides./parameter_events.publisher.reliability
  robot_name
  update_rate
  use_sim_time
```

#### 2. Inspect Parameter Value
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 param get /configurable_robot_node robot_name
```
*What this checks:* Reads the current value and data type of the `robot_name` parameter from the running node.
*Expected Output:*
```text
String value is: apollo_rover
```

#### 3. Inspect Parameter Descriptor & Range Limits
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 param describe /configurable_robot_node max_speed
```
*What this checks:* Displays the data type and human-readable help description attached to `max_speed` so you know its allowed range (`0.1` to `3.0`).
*Expected Output:*
```text
Parameter name: max_speed
  Type: double
  Description: Maximum linear velocity limit in meters/second (0.1 to 3.0).
  Constraints:
```

#### 4. Dynamically Modify Parameter (Valid Modification)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 param set /configurable_robot_node max_speed 2.5
```
*What this runs:* Updates `max_speed` to `2.5` while the node is still running; Terminal 1 immediately starts logging `Max speed limit = 2.50 m/s`.
*Expected Output:*
```text
Set parameter successful
```

#### 5. Test Validation Rejection (Invalid Out-of-Range Value)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 param set /configurable_robot_node max_speed 5.0
```
*What this runs:* Tests setting an unsafe speed (`5.0`); the node's validation callback rejects it and keeps `max_speed` at `2.50 m/s`.
*Expected Output (Python node; C++ omits `(received 5.0)`):*
```text
Setting parameter failed: max_speed must be between 0.1 and 3.0 m/s (received 5.0)
```

#### 6. Dynamically Change Update Rate (Recalculates Timer on the Fly)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 param set /configurable_robot_node update_rate 5.0
```
*What this runs:* Changes the timer speed from `2.0 Hz` to `5.0 Hz` live, so Terminal 1 starts printing status messages 5 times per second.
*Expected Output:*
```text
Set parameter successful
```

#### 7. Disable Robot Operations Dynamically
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 param set /configurable_robot_node enabled false
```
*What this runs:* Turns off the robot's master `enabled` switch; Terminal 1 immediately switches to `[WARN] ... Robot is currently DISABLED`.
*Expected Output:*
```text
Set parameter successful
```

### Scenario D: Launching with YAML Configuration

> [!CAUTION]
> **Stop Terminal 1 Before Launching**
>
> If you still have `configurable_robot_node_py` (Scenario A) or `configurable_robot_node_cpp` (Scenario B) running in Terminal 1, press **`Ctrl+C`** to stop it first! `configurable_robot.launch.py` also starts `/configurable_robot_node` — running two nodes with the exact same name causes duplicate-node warnings and ambiguous `ros2 param get/set` behavior.

> [!NOTE]
> **Why Launch with YAML Instead of Scenarios A/B?**
>
> Parameter changes made via `ros2 param set` in Scenario C disappear as soon as the node exits. Launching with `config/robot_params.yaml` loads persistent startup settings automatically (`robot_name: warehouse_bot_alpha`, `max_speed: 1.8`, `update_rate: 4.0`) without re-typing CLI commands every time the robot boots.

**Terminal 1 — Launch Node with YAML Parameters:**
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 launch ros2_learning_parameters configurable_robot.launch.py
```
*What this runs:* Starts `/configurable_robot_node` and automatically loads all startup settings from `config/robot_params.yaml`.
*Expected Output:*
```text
[INFO] [launch]: All log files can be found below /home/ajay/.ros/log/...
[INFO] [launch]: Default logging verbosity is set to INFO
[INFO] [configurable_robot_node-1]: process started with pid [...]
[configurable_robot_node-1] [INFO] [configurable_robot_node]: ==================================================
[configurable_robot_node-1] [INFO] [configurable_robot_node]: Configurable Robot Node started with parameters:
[configurable_robot_node-1] [INFO] [configurable_robot_node]:   * robot_name  : warehouse_bot_alpha
[configurable_robot_node-1] [INFO] [configurable_robot_node]:   * max_speed   : 1.80 m/s
[configurable_robot_node-1] [INFO] [configurable_robot_node]:   * update_rate : 4.0 Hz
[configurable_robot_node-1] [INFO] [configurable_robot_node]:   * enabled     : True
[configurable_robot_node-1] [INFO] [configurable_robot_node]: ==================================================
[configurable_robot_node-1] [INFO] [configurable_robot_node]: [warehouse_bot_alpha] Operating nominal: Max speed limit = 1.80 m/s @ 4.0 Hz
```

**Terminal 2 — Verify Loaded YAML Parameters:**
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 node list
```
*What this checks:* Confirms `/configurable_robot_node` is running and visible on the ROS 2 network.
*Expected Output:*
```text
/configurable_robot_node
```

```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 param get /configurable_robot_node robot_name
```
*What this checks:* Verifies that `robot_name` was loaded from `robot_params.yaml` instead of using the default `apollo_rover`.
*Expected Output:*
```text
String value is: warehouse_bot_alpha
```

```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 param get /configurable_robot_node max_speed
```
*What this checks:* Verifies that `max_speed` was loaded from `robot_params.yaml` (`1.8` instead of `1.0`).
*Expected Output:*
```text
Double value is: 1.8
```

---

## ❓ Stage 7: Questions & Challenge Exercises

### Conceptual Review Questions
1. **What is the difference between a ROS 2 Parameter and a ROS 2 Topic?**
   <details>
   <summary>Click to view answer</summary>

   Topics stream continuous, dynamic time-series data (sensor readings, control velocity). Parameters represent static or infrequently updated configuration settings (robot dimensions, gain constants, operational limits).
   </details>

2. **How does an `on_set_parameters_callback` prevent invalid state changes?**
   <details>
   <summary>Click to view answer</summary>

   When a client submits a parameter change request, the callback evaluates the incoming value against domain constraints. If the value is invalid, returning `SetParametersResult(successful=False, reason="...")` rejects the update, preserving the prior valid value.
   </details>

3. **How do you load a YAML file of parameters directly from the CLI without a launch file?**
   <details>
   <summary>Click to view answer</summary>

   Run: `ros2 run <pkg> <executable> --ros-args --params-file <path_to_yaml>`.
   </details>

### Challenge: Strict Limits Robot Node with E-Stop Interlock
Implement `StrictLimitsRobotNode` with parameters:
- `robot_name` (string)
- `max_speed` (double, bounded to [0.0, 2.0])
- `enabled` (bool)
- `emergency_stop_triggered` (bool, default false)

Rules:
1. If `emergency_stop_triggered` is set to `True`, the node automatically forces `enabled=False` and `max_speed=0.0`.
2. Any subsequent attempt to set `max_speed > 0.0` while `emergency_stop_triggered` remains `True` must be strictly rejected.

---

## 💡 Stage 8: Challenge Solution

> 💡 **Solutions & Run Commands:** See [solutions/README.md](solutions/README.md) for the complete Python & C++ `strict_limits_node` source code, build steps, and verification commands.

---

## 🛠️ Stage 9: Troubleshooting Guide

| Issue | Cause | Resolution |
|---|---|---|
| `Node not found` | Targeted binary name (e.g. `/configurable_robot_node_cpp`) instead of the node name. | Use `/configurable_robot_node` as the target node name for both Python and C++ nodes. |
| `Setting parameter failed: max_speed must be between 0.1 and 3.0 m/s` | Value violated dynamic validation constraint. | Pass a numerical value within the allowed bounds. |
| Parameter change has no effect on running node | Node did not implement or register `add_on_set_parameters_callback`. | Ensure the callback updates internal variables upon receiving parameter change events. |
| YAML parameters not loaded | YAML node namespace/name mismatch. | Ensure the top-level key in `robot_params.yaml` matches the exact ROS 2 node name. |
| Timer frequency doesn't change | Timer was not re-created or reset with the new period. | Cancel previous timer and instantiate a new timer with the updated frequency in the callback. |

---

## 🔄 Stage 10: Curriculum Flow: Transition to Lesson 06

```mermaid
flowchart LR
    L5["Lesson 05: Parameters\n(Dynamic Reconfiguration & YAML)"] -->|Multi-Node Orchestration| L6["Lesson 06: Launch Files\n(Process Orchestration & Event Handlers)"]
```

> **Why Launch Systems?** Launching 10+ nodes manually in separate terminal windows with complex parameters and remappings is prone to operator error.
>
> In **Lesson 06**, you will learn **ROS 2 Launch Systems**—automating startup, passing launch arguments, event-driven process lifecycles, and multi-robot namespaces!

- ⬅️ **Previous Lesson:** [Lesson 04: Actions & Navigation](../ros2_learning_actions/README.md)
- ➡️ **Next Lesson:** [Lesson 06: Python Launch Systems](../ros2_learning_launch/README.md)
