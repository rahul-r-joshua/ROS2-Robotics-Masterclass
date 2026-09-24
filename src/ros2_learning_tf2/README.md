# Lesson 07: ROS 2 TF2 & SimpleBot Kinematics (Python & C++)

**Author:** Rahul Ramasamy  
- **GitHub:** [https://github.com/rahul-r-joshua](https://github.com/rahul-r-joshua)  
- **Portfolio:** [https://rahul-r-joshua.github.io/portfolio/](https://rahul-r-joshua.github.io/portfolio/)  
- **LinkedIn:** [https://www.linkedin.com/in/rahul-ramasamy-in/](https://www.linkedin.com/in/rahul-ramasamy-in/)  
- **Email:** rahul.r.joshua123@gmail.com  

<div align="center">
  <img src="../../assets/gifs/lesson07_tf2_urdf_kinematics_hd.gif" alt="Lesson 07 TF2 Spatial Transforms Demonstration" width="100%"/>
</div>

---

## 🎯 Learning Objectives

By the end of this lesson, you will be able to:
1. Explain the purpose of **TF2 (Transform Library v2)** in tracking spatial relationships between coordinate frames over time.
2. Structure a unified package (`ros2_learning_tf2`) implementing broadcasters and listeners in both **Python** and **C++**.
3. Publish permanent geometric relationships using `StaticTransformBroadcaster`.
4. Publish continuous time-varying kinematic motion using `TransformBroadcaster`.
5. Query the buffered transform tree using `Buffer` and `TransformListener` to convert sensor observations into robot and global reference frames.
6. Visualize the **SimpleBot** URDF model, coordinate axes, and lidar frame relationships in **RViz2**.
7. Debug TF trees using ROS 2 CLI tools (`view_frames`, `tf2_echo`, `tf2_monitor`).

---

## 🧠 Concepts

- **Coordinate Frame:** A reference Cartesian coordinate system attached to a physical link or virtual landmark (e.g. `world`, `robot_base`, `laser_sensor`, `camera_link`).
- **Static Transform:** A fixed spatial translation and rotation that does not change over time (e.g., a sensor rigidly bolted to the chassis).
- **Dynamic Transform:** A time-stamped translation and rotation that evolves as joints articulate or the mobile base navigates through space.
- **TF Buffer:** An in-memory sliding time window storing recent transform messages, allowing nodes to interpolate transforms at any instant $t$.
- **Transform Listener:** Subscribes to `/tf` and `/tf_static`, caching incoming transforms into the buffer for spatial vector queries.

---

## 🏗️ Architecture Diagrams

### SimpleBot Coordinate Tree
```mermaid
graph TD
    world["world (Global Reference Frame)"]
    base["robot_base (Chassis Origin)"]
    laser["laser_sensor (Static Lidar Mount: +0.20m X, +0.15m Z)"]
    cam["camera_link (Static Camera: +0.10m X, +0.45m Z, Pitch 0.2 rad)"]
    
    world -->|"Dynamic TF (10 Hz Odometry)"| base
    base -->|"Static TF (Rigid Mount)"| laser
    base -->|"Static TF (Challenge Solution)"| cam
```

### 🤖 Lesson 07 Robot Model: SimpleBot URDF Kinematic Structure

To ensure learners understand the kinematic concepts before running commands, Lesson 07 introduces **SimpleBot**—a self-contained differential-drive robot model defined in `urdf/simplebot.urdf`. All spatial dimensions are specified in meters:

```text
world (Global Reference Frame)
  └── robot_base (Chassis: 0.40 x 0.30 x 0.15 m)
        ├── left_wheel (Continuous joint, radius 0.08 m)
        ├── right_wheel (Continuous joint, radius 0.08 m)
        ├── laser_sensor (Fixed distance sensor mount: +0.20m X, +0.15m Z)
        └── camera_link (Fixed optical reference frame: +0.10m X, +0.45m Z)
```

> [!NOTE]
> All execution and verification commands for Lesson 07 are located in the proper sequence (Steps 1–5) in the [Running & Verifying Transforms](#-stage-6-running--verifying-transforms) section below.

---

## 📁 Stage 1: Prerequisite Verification

Ensure ROS 2 Humble and TF2 utilities are installed:

```bash
source /opt/ros/humble/setup.bash
ros2 pkg prefix tf2_ros
```

---

## 📁 Stage 2: Package Creation & Directory Setup

Create the unified package inside `~/ros2_basics_ws/src`:

```bash
mkdir -p ~/ros2_basics_ws/src
cd ~/ros2_basics_ws/src
ros2 pkg create --build-type ament_cmake ros2_learning_tf2 --dependencies rclcpp rclpy geometry_msgs tf2 tf2_ros tf2_geometry_msgs
```

Create required subdirectories:

```bash
cd ~/ros2_basics_ws/src/ros2_learning_tf2
mkdir -p src
mkdir -p include/ros2_learning_tf2
mkdir -p ros2_learning_tf2
mkdir -p launch
mkdir -p urdf
mkdir -p rviz
mkdir -p solutions
touch ros2_learning_tf2/__init__.py
```

### Target File Inventory
```
ros2_learning_tf2/
├── CMakeLists.txt
├── package.xml
├── README.md
├── launch/
│   ├── tf2_demo.launch.py
│   └── view_simplebot.launch.py
├── urdf/
│   └── simplebot.urdf
├── rviz/
│   └── simplebot.rviz
├── include/
│   └── ros2_learning_tf2/
│       ├── static_frame_broadcaster.hpp
│       ├── dynamic_frame_broadcaster.hpp
│       ├── sensor_coordinate_listener.hpp
│       └── camera_frame_broadcaster.hpp
├── ros2_learning_tf2/
│   ├── __init__.py
│   ├── static_frame_broadcaster.py
│   ├── dynamic_frame_broadcaster.py
│   └── sensor_coordinate_listener.py
├── src/
│   ├── static_frame_broadcaster.cpp
│   ├── dynamic_frame_broadcaster.cpp
│   └── sensor_coordinate_listener.cpp
└── solutions/
    ├── README.md
    ├── camera_frame_broadcaster.py
    └── camera_frame_broadcaster.cpp

```

---

## 💻 Stage 3: Source Code Implementation

---

### Step 3.1: Python Static Frame Broadcaster (`ros2_learning_tf2/static_frame_broadcaster.py`)

Create the file:
```bash
touch ~/ros2_basics_ws/src/ros2_learning_tf2/ros2_learning_tf2/static_frame_broadcaster.py
chmod +x ~/ros2_basics_ws/src/ros2_learning_tf2/ros2_learning_tf2/static_frame_broadcaster.py
gedit ~/ros2_basics_ws/src/ros2_learning_tf2/ros2_learning_tf2/static_frame_broadcaster.py &
```

Paste the complete code:
```python
#!/usr/bin/env python3
"""
Lesson 07: Static Frame Broadcaster (Python)
Author: Rahul Ramasamy
"""

import rclpy
from rclpy.executors import ExternalShutdownException
from rclpy.node import Node
from geometry_msgs.msg import TransformStamped
from tf2_ros.static_transform_broadcaster import StaticTransformBroadcaster


class StaticFrameBroadcaster(Node):
    def __init__(self):
        super().__init__('static_frame_broadcaster')
        self._broadcaster = StaticTransformBroadcaster(self)

        transform = TransformStamped()
        transform.header.stamp = self.get_clock().now().to_msg()
        transform.header.frame_id = 'robot_base'
        transform.child_frame_id = 'laser_sensor'

        transform.transform.translation.x = 0.20
        transform.transform.translation.y = 0.0
        transform.transform.translation.z = 0.15

        transform.transform.rotation.x = 0.0
        transform.transform.rotation.y = 0.0
        transform.transform.rotation.z = 0.0
        transform.transform.rotation.w = 1.0

        self._broadcaster.sendTransform(transform)
        self.get_logger().info(
            f"Published STATIC transform (Python): '{transform.header.frame_id}' -> '{transform.child_frame_id}' "
            f"[x={transform.transform.translation.x}, y={transform.transform.translation.y}, z={transform.transform.translation.z}]"
        )


def main(args=None):
    rclpy.init(args=args)
    node = StaticFrameBroadcaster()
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

### Step 3.2: C++ Static Frame Broadcaster (`src/static_frame_broadcaster.cpp`)

Create the file:
```bash
touch ~/ros2_basics_ws/src/ros2_learning_tf2/src/static_frame_broadcaster.cpp
gedit ~/ros2_basics_ws/src/ros2_learning_tf2/src/static_frame_broadcaster.cpp &
```

Paste the complete code:
```cpp
/**
 * @file static_frame_broadcaster.cpp
 * @brief Lesson 07: Static Frame Broadcaster in C++
 * @author Rahul Ramasamy
 */

#include <memory>
#include "rclcpp/rclcpp.hpp"
#include "geometry_msgs/msg/transform_stamped.hpp"
#include "tf2_ros/static_transform_broadcaster.h"

class StaticFrameBroadcaster : public rclcpp::Node
{
public:
  StaticFrameBroadcaster()
  : Node("static_frame_broadcaster")
  {
    broadcaster_ = std::make_shared<tf2_ros::StaticTransformBroadcaster>(this);

    geometry_msgs::msg::TransformStamped t;
    t.header.stamp = this->get_clock()->now();
    t.header.frame_id = "robot_base";
    t.child_frame_id = "laser_sensor";

    t.transform.translation.x = 0.20;
    t.transform.translation.y = 0.0;
    t.transform.translation.z = 0.15;

    t.transform.rotation.x = 0.0;
    t.transform.rotation.y = 0.0;
    t.transform.rotation.z = 0.0;
    t.transform.rotation.w = 1.0;

    broadcaster_->sendTransform(t);

    RCLCPP_INFO(this->get_logger(),
      "Published STATIC transform (C++): '%s' -> '%s' [x=%.2f, y=%.2f, z=%.2f]",
      t.header.frame_id.c_str(), t.child_frame_id.c_str(),
      t.transform.translation.x, t.transform.translation.y, t.transform.translation.z);
  }

private:
  std::shared_ptr<tf2_ros::StaticTransformBroadcaster> broadcaster_;
};

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<StaticFrameBroadcaster>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
```

---

### Step 3.3: Python Dynamic Frame Broadcaster (`ros2_learning_tf2/dynamic_frame_broadcaster.py`)

Create the file:
```bash
touch ~/ros2_basics_ws/src/ros2_learning_tf2/ros2_learning_tf2/dynamic_frame_broadcaster.py
chmod +x ~/ros2_basics_ws/src/ros2_learning_tf2/ros2_learning_tf2/dynamic_frame_broadcaster.py
gedit ~/ros2_basics_ws/src/ros2_learning_tf2/ros2_learning_tf2/dynamic_frame_broadcaster.py &
```

Paste the complete code:
```python
#!/usr/bin/env python3
"""
Lesson 07: Dynamic Frame Broadcaster (Python)
Author: Rahul Ramasamy
"""

import math
import rclpy
from rclpy.executors import ExternalShutdownException
from rclpy.node import Node
from geometry_msgs.msg import TransformStamped
from tf2_ros import TransformBroadcaster


class DynamicFrameBroadcaster(Node):
    def __init__(self):
        super().__init__('dynamic_frame_broadcaster')
        self._broadcaster = TransformBroadcaster(self)
        self.step = 0

        self.timer = self.create_timer(0.1, self._broadcast_transform)
        self.get_logger().info("Dynamic TF broadcaster active (Python): 'world' -> 'robot_base' @ 10 Hz")

    def _broadcast_transform(self):
        self.step += 1
        t = self.step * 0.1

        x_pos = 0.2 * t
        yaw = 0.1 * math.sin(t)

        transform = TransformStamped()
        transform.header.stamp = self.get_clock().now().to_msg()
        transform.header.frame_id = 'world'
        transform.child_frame_id = 'robot_base'

        transform.transform.translation.x = round(x_pos, 3)
        transform.transform.translation.y = round(0.5 * math.sin(t * 0.5), 3)
        transform.transform.translation.z = 0.0

        transform.transform.rotation.x = 0.0
        transform.transform.rotation.y = 0.0
        transform.transform.rotation.z = math.sin(yaw / 2.0)
        transform.transform.rotation.w = math.cos(yaw / 2.0)

        self._broadcaster.sendTransform(transform)


def main(args=None):
    rclpy.init(args=args)
    node = DynamicFrameBroadcaster()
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

### Step 3.4: C++ Dynamic Frame Broadcaster (`src/dynamic_frame_broadcaster.cpp`)

Create the file:
```bash
touch ~/ros2_basics_ws/src/ros2_learning_tf2/src/dynamic_frame_broadcaster.cpp
gedit ~/ros2_basics_ws/src/ros2_learning_tf2/src/dynamic_frame_broadcaster.cpp &
```

Paste the complete code:
```cpp
/**
 * @file dynamic_frame_broadcaster.cpp
 * @brief Lesson 07: Dynamic Frame Broadcaster in C++
 * @author Rahul Ramasamy
 */

#include <chrono>
#include <cmath>
#include <memory>
#include "rclcpp/rclcpp.hpp"
#include "geometry_msgs/msg/transform_stamped.hpp"
#include "tf2_ros/transform_broadcaster.h"

using namespace std::chrono_literals;

class DynamicFrameBroadcaster : public rclcpp::Node
{
public:
  DynamicFrameBroadcaster()
  : Node("dynamic_frame_broadcaster"), step_(0)
  {
    broadcaster_ = std::make_unique<tf2_ros::TransformBroadcaster>(*this);

    timer_ = this->create_wall_timer(
      100ms, std::bind(&DynamicFrameBroadcaster::broadcast_transform, this));

    RCLCPP_INFO(this->get_logger(),
      "Dynamic TF broadcaster active (C++): broadcasting 'world' -> 'robot_base' @ 10 Hz");
  }

private:
  void broadcast_transform()
  {
    step_++;
    double t = step_ * 0.1;

    double x_pos = 0.2 * t;
    double yaw = 0.1 * std::sin(t);

    geometry_msgs::msg::TransformStamped transform;
    transform.header.stamp = this->get_clock()->now();
    transform.header.frame_id = "world";
    transform.child_frame_id = "robot_base";

    transform.transform.translation.x = std::round(x_pos * 1000.0) / 1000.0;
    transform.transform.translation.y = std::round(0.5 * std::sin(t * 0.5) * 1000.0) / 1000.0;
    transform.transform.translation.z = 0.0;

    transform.transform.rotation.x = 0.0;
    transform.transform.rotation.y = 0.0;
    transform.transform.rotation.z = std::sin(yaw / 2.0);
    transform.transform.rotation.w = std::cos(yaw / 2.0);

    broadcaster_->sendTransform(transform);
  }

  size_t step_;
  std::unique_ptr<tf2_ros::TransformBroadcaster> broadcaster_;
  rclcpp::TimerBase::SharedPtr timer_;
};

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<DynamicFrameBroadcaster>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
```

---

### Step 3.5: Python Sensor Coordinate Listener (`ros2_learning_tf2/sensor_coordinate_listener.py`)

Create the file:
```bash
touch ~/ros2_basics_ws/src/ros2_learning_tf2/ros2_learning_tf2/sensor_coordinate_listener.py
chmod +x ~/ros2_basics_ws/src/ros2_learning_tf2/ros2_learning_tf2/sensor_coordinate_listener.py
gedit ~/ros2_basics_ws/src/ros2_learning_tf2/ros2_learning_tf2/sensor_coordinate_listener.py &
```

Paste the complete code:
```python
#!/usr/bin/env python3
"""
Lesson 07: Sensor Coordinate Listener (Python)
Author: Rahul Ramasamy
"""

import rclpy
from rclpy.duration import Duration
from rclpy.executors import ExternalShutdownException
from rclpy.node import Node
from tf2_ros import TransformException
from tf2_ros.buffer import Buffer
from tf2_ros.transform_listener import TransformListener


class SensorCoordinateListener(Node):
    def __init__(self):
        super().__init__('sensor_coordinate_listener')
        self.tf_buffer = Buffer()
        self.tf_listener = TransformListener(self.tf_buffer, self)

        self.timer = self.create_timer(1.0, self._lookup_and_transform)
        self.get_logger().info("SensorCoordinateListener ready (Python). Listening for 'world' <-> 'laser_sensor'...")

    def _lookup_and_transform(self):
        obstacle_in_laser_x = 1.50
        obstacle_in_laser_y = 0.0

        try:
            # Specify 0.2s timeout to prevent startup failures while TF buffer populates initial frames
            tf_world_to_laser = self.tf_buffer.lookup_transform(
                'world', 'laser_sensor', rclpy.time.Time(),
                timeout=Duration(seconds=0.2)
            )
            laser_world_x = tf_world_to_laser.transform.translation.x
            laser_world_y = tf_world_to_laser.transform.translation.y

            tf_base_to_laser = self.tf_buffer.lookup_transform(
                'robot_base', 'laser_sensor', rclpy.time.Time(),
                timeout=Duration(seconds=0.2)
            )
            laser_base_x = tf_base_to_laser.transform.translation.x
            obstacle_base_x = obstacle_in_laser_x + laser_base_x

            self.get_logger().info(
                f"[COORDINATE RESOLUTION]\n"
                f"  * Detected Obstacle in 'laser_sensor' frame : (x={obstacle_in_laser_x:.2f} m, y={obstacle_in_laser_y:.2f} m)\n"
                f"  * Obstacle in 'robot_base' frame            : (x={obstacle_base_x:.2f} m)\n"
                f"  * Laser Sensor origin in 'world' frame     : (x={laser_world_x:.2f} m, y={laser_world_y:.2f} m)\n"
                f"  -------------------------------------------------------"
            )
        except TransformException as ex:
            self.get_logger().warn(f"Transform lookup waiting: {ex}")


def main(args=None):
    rclpy.init(args=args)
    node = SensorCoordinateListener()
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

### Step 3.6: C++ Sensor Coordinate Listener (`src/sensor_coordinate_listener.cpp`)

Create the file:
```bash
touch ~/ros2_basics_ws/src/ros2_learning_tf2/src/sensor_coordinate_listener.cpp
gedit ~/ros2_basics_ws/src/ros2_learning_tf2/src/sensor_coordinate_listener.cpp &
```

Paste the complete code:
```cpp
/**
 * @file sensor_coordinate_listener.cpp
 * @brief Lesson 07: Sensor Coordinate Listener in C++
 * @author Rahul Ramasamy
 */

#include <chrono>
#include <memory>
#include "rclcpp/rclcpp.hpp"
#include "geometry_msgs/msg/transform_stamped.hpp"
#include "tf2/exceptions.h"
#include "tf2/time.h"
#include "tf2_ros/transform_listener.h"
#include "tf2_ros/buffer.h"

using namespace std::chrono_literals;

class SensorCoordinateListener : public rclcpp::Node
{
public:
  SensorCoordinateListener()
  : Node("sensor_coordinate_listener")
  {
    tf_buffer_ = std::make_unique<tf2_ros::Buffer>(this->get_clock());
    tf_listener_ = std::make_shared<tf2_ros::TransformListener>(*tf_buffer_);

    timer_ = this->create_wall_timer(
      1s, std::bind(&SensorCoordinateListener::lookup_and_transform, this));

    RCLCPP_INFO(this->get_logger(),
      "SensorCoordinateListener ready (C++). Listening for 'world' <-> 'laser_sensor' transforms...");
  }

private:
  void lookup_and_transform()
  {
    double obstacle_in_laser_x = 1.50;
    double obstacle_in_laser_y = 0.0;

    try {
      // Specify 0.2s timeout to prevent startup failures while TF buffer populates initial frames
      geometry_msgs::msg::TransformStamped tf_world_to_laser =
        tf_buffer_->lookupTransform("world", "laser_sensor", tf2::TimePointZero, tf2::durationFromSec(0.2));

      double laser_world_x = tf_world_to_laser.transform.translation.x;
      double laser_world_y = tf_world_to_laser.transform.translation.y;

      geometry_msgs::msg::TransformStamped tf_base_to_laser =
        tf_buffer_->lookupTransform("robot_base", "laser_sensor", tf2::TimePointZero, tf2::durationFromSec(0.2));

      double laser_base_x = tf_base_to_laser.transform.translation.x;
      double obstacle_base_x = obstacle_in_laser_x + laser_base_x;

      RCLCPP_INFO(this->get_logger(),
        "[COORDINATE RESOLUTION]\n"
        "  * Detected Obstacle in 'laser_sensor' frame : (x=%.2f m, y=%.2f m)\n"
        "  * Obstacle in 'robot_base' frame            : (x=%.2f m)\n"
        "  * Laser Sensor origin in 'world' frame     : (x=%.2f m, y=%.2f m)\n"
        "  -------------------------------------------------------",
        obstacle_in_laser_x, obstacle_in_laser_y, obstacle_base_x, laser_world_x, laser_world_y);

    } catch (const tf2::TransformException & ex) {
      RCLCPP_WARN(this->get_logger(), "Transform lookup waiting: %s", ex.what());
    }
  }

  std::unique_ptr<tf2_ros::Buffer> tf_buffer_;
  std::shared_ptr<tf2_ros::TransformListener> tf_listener_{nullptr};
  rclcpp::TimerBase::SharedPtr timer_;
};

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<SensorCoordinateListener>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
```

---

### Step 3.7: Robot Model URDF Kinematics (`urdf/simplebot.urdf`)

Create the URDF robot model:
```bash
touch ~/ros2_basics_ws/src/ros2_learning_tf2/urdf/simplebot.urdf
gedit ~/ros2_basics_ws/src/ros2_learning_tf2/urdf/simplebot.urdf &
```

Paste the complete URDF XML content:
```xml
<?xml version="1.0"?>
<!--
  SimpleBot: Educational Differential-Drive Robot Model for TF2 & URDF Learning
  Curriculum: ROS 2 Robotics Learning Lab - Level 1: ROS 2 Fundamentals
  
  TF Tree Structure:
  world
    └── robot_base
          ├── left_wheel
          ├── right_wheel
          ├── sensor_link
          └── camera_link
-->
<robot name="simplebot">

  <!-- Materials for RViz visualization -->
  <material name="chassis_blue">
    <color rgba="0.1 0.3 0.8 1.0"/>
  </material>

  <material name="wheel_black">
    <color rgba="0.1 0.1 0.1 1.0"/>
  </material>

  <material name="sensor_red">
    <color rgba="0.9 0.1 0.1 1.0"/>
  </material>

  <material name="camera_grey">
    <color rgba="0.3 0.3 0.3 1.0"/>
  </material>

  <!-- Base Link / Chassis -->
  <link name="robot_base">
    <visual>
      <origin xyz="0 0 0.075" rpy="0 0 0"/>
      <geometry>
        <box size="0.40 0.30 0.15"/>
      </geometry>
      <material name="chassis_blue"/>
    </visual>
    <collision>
      <origin xyz="0 0 0.075" rpy="0 0 0"/>
      <geometry>
        <box size="0.40 0.30 0.15"/>
      </geometry>
    </collision>
  </link>

  <!-- Left Wheel -->
  <link name="left_wheel">
    <visual>
      <origin xyz="0 0 0" rpy="1.57079632679 0 0"/>
      <geometry>
        <cylinder radius="0.08" length="0.04"/>
      </geometry>
      <material name="wheel_black"/>
    </visual>
    <collision>
      <origin xyz="0 0 0" rpy="1.57079632679 0 0"/>
      <geometry>
        <cylinder radius="0.08" length="0.04"/>
      </geometry>
    </collision>
  </link>

  <joint name="left_wheel_joint" type="continuous">
    <parent link="robot_base"/>
    <child link="left_wheel"/>
    <origin xyz="0.0 0.17 0.04" rpy="0 0 0"/>
    <axis xyz="0 1 0"/>
  </joint>

  <!-- Right Wheel -->
  <link name="right_wheel">
    <visual>
      <origin xyz="0 0 0" rpy="1.57079632679 0 0"/>
      <geometry>
        <cylinder radius="0.08" length="0.04"/>
      </geometry>
      <material name="wheel_black"/>
    </visual>
    <collision>
      <origin xyz="0 0 0" rpy="1.57079632679 0 0"/>
      <geometry>
        <cylinder radius="0.08" length="0.04"/>
      </geometry>
    </collision>
  </link>

  <joint name="right_wheel_joint" type="continuous">
    <parent link="robot_base"/>
    <child link="right_wheel"/>
    <origin xyz="0.0 -0.17 0.04" rpy="0 0 0"/>
    <axis xyz="0 1 0"/>
  </joint>

  <!-- Front Laser / Distance Sensor -->
  <link name="sensor_link">
    <visual>
      <origin xyz="0 0 0.04" rpy="0 0 0"/>
      <geometry>
        <cylinder radius="0.05" length="0.08"/>
      </geometry>
      <material name="sensor_red"/>
    </visual>
    <collision>
      <origin xyz="0 0 0.04" rpy="0 0 0"/>
      <geometry>
        <cylinder radius="0.05" length="0.08"/>
      </geometry>
    </collision>
  </link>

  <joint name="sensor_joint" type="fixed">
    <parent link="robot_base"/>
    <child link="sensor_link"/>
    <origin xyz="0.15 0.0 0.15" rpy="0 0 0"/>
  </joint>

  <!-- Forward Optical / Camera Frame -->
  <link name="camera_link">
    <visual>
      <origin xyz="0 0 0" rpy="0 0 0"/>
      <geometry>
        <box size="0.04 0.08 0.04"/>
      </geometry>
      <material name="camera_grey"/>
    </visual>
    <collision>
      <origin xyz="0 0 0" rpy="0 0 0"/>
      <geometry>
        <box size="0.04 0.08 0.04"/>
      </geometry>
    </collision>
  </link>

  <joint name="camera_joint" type="fixed">
    <parent link="robot_base"/>
    <child link="camera_link"/>
    <origin xyz="0.20 0.0 0.08" rpy="0 0 0"/>
  </joint>

</robot>
```

---

### Step 3.8: TF2 Multi-Node Demo Launch File (`launch/tf2_demo.launch.py`)

Create the multi-node launch file:
```bash
touch ~/ros2_basics_ws/src/ros2_learning_tf2/launch/tf2_demo.launch.py
gedit ~/ros2_basics_ws/src/ros2_learning_tf2/launch/tf2_demo.launch.py &
```

Paste the complete launch description:
```python
from launch import LaunchDescription
from launch_ros.actions import Node


def generate_launch_description():
    """Starts static broadcaster, dynamic broadcaster, and listener nodes together."""
    return LaunchDescription([
        Node(
            package='ros2_learning_tf2',
            executable='static_frame_broadcaster',
            name='static_broadcaster',
            output='screen'
        ),
        Node(
            package='ros2_learning_tf2',
            executable='dynamic_frame_broadcaster',
            name='dynamic_broadcaster',
            output='screen'
        ),
        Node(
            package='ros2_learning_tf2',
            executable='sensor_coordinate_listener',
            name='coord_listener',
            output='screen'
        ),
    ])
```

---

### Step 3.9: SimpleBot Visualization Launch File (`launch/view_simplebot.launch.py`)

Create the SimpleBot visualizer launch file:
```bash
touch ~/ros2_basics_ws/src/ros2_learning_tf2/launch/view_simplebot.launch.py
gedit ~/ros2_basics_ws/src/ros2_learning_tf2/launch/view_simplebot.launch.py &
```

Paste the complete code:
```python
#!/usr/bin/env python3
"""
Launch file to visualize the SimpleBot URDF model and TF tree.
Starts:
1. robot_state_publisher (broadcasts TF transforms from URDF)
2. joint_state_publisher (publishes default wheel joint angles)
3. static_transform_publisher (connects world to robot_base)
4. rviz2 (optional 3D visualizer, toggled via use_rviz argument)
"""

import os
from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.conditions import IfCondition
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node


def generate_launch_description():
    pkg_share = get_package_share_directory('ros2_learning_tf2')

    urdf_path = os.path.join(pkg_share, 'urdf', 'simplebot.urdf')
    rviz_config_path = os.path.join(pkg_share, 'rviz', 'simplebot.rviz')

    with open(urdf_path, 'r') as urdf_file:
        robot_description = urdf_file.read()

    use_rviz = LaunchConfiguration('use_rviz')

    declare_use_rviz_arg = DeclareLaunchArgument(
        'use_rviz',
        default_value='false',
        description='Whether to launch RViz2 for 3D visualization (optional)'
    )

    # 1. Robot State Publisher: calculates link transforms and publishes to /tf
    robot_state_publisher_node = Node(
        package='robot_state_publisher',
        executable='robot_state_publisher',
        name='robot_state_publisher',
        output='screen',
        parameters=[{'robot_description': robot_description}]
    )

    # 2. Joint State Publisher: publishes joint states for continuous wheel joints
    joint_state_publisher_node = Node(
        package='joint_state_publisher',
        executable='joint_state_publisher',
        name='joint_state_publisher',
        output='screen'
    )

    # 3. Static Transform Publisher: connects world -> robot_base
    static_world_to_base_node = Node(
        package='tf2_ros',
        executable='static_transform_publisher',
        name='static_world_broadcaster',
        arguments=['--x', '0', '--y', '0', '--z', '0',
                   '--yaw', '0', '--pitch', '0', '--roll', '0',
                   '--frame-id', 'world', '--child-frame-id', 'robot_base'],
        output='screen'
    )

    # 4. RViz2 visualization (Optional)
    rviz_node = Node(
        package='rviz2',
        executable='rviz2',
        name='rviz2',
        arguments=['-d', rviz_config_path],
        output='screen',
        condition=IfCondition(use_rviz)
    )

    return LaunchDescription([
        declare_use_rviz_arg,
        robot_state_publisher_node,
        joint_state_publisher_node,
        static_world_to_base_node,
        rviz_node
    ])
```

---

### Step 3.10: RViz Configuration File (`rviz/simplebot.rviz`)

Create the RViz layout file:
```bash
touch ~/ros2_basics_ws/src/ros2_learning_tf2/rviz/simplebot.rviz
gedit ~/ros2_basics_ws/src/ros2_learning_tf2/rviz/simplebot.rviz &
```

Paste the configuration:
```yaml
Panels:
  - Class: rviz_common/Displays
    Help Height: 78
    Name: Displays
Visualization Manager:
  Class: ""
  Displays:
    - Alpha: 0.5
      Cell Size: 1
      Class: rviz_default_plugins/Grid
      Color: 160; 160; 164
      Enabled: true
      Name: Grid
      Value: true
    - Alpha: 1
      Class: rviz_default_plugins/RobotModel
      Collision Enabled: false
      Description Source: Topic
      Description Topic:
        Value: /robot_description
      Enabled: true
      Name: RobotModel
      Visual Enabled: true
    - Class: rviz_default_plugins/TF
      Enabled: true
      Marker Scale: 0.5
      Name: TF
      Show Axes: true
      Show Names: true
      Value: true
  Enabled: true
  Global Options:
    Background Color: 48; 48; 48
    Fixed Frame: world
    Frame Rate: 30
  Name: root
```

---

### Step 3.11: C++ Header Files (`include/ros2_learning_tf2/*.hpp`)

For modular C++ development, header files declare the node classes and members:

#### 1. `include/ros2_learning_tf2/static_frame_broadcaster.hpp`
```cpp
#pragma once

#include <memory>
#include "rclcpp/rclcpp.hpp"
#include "geometry_msgs/msg/transform_stamped.hpp"
#include "tf2_ros/static_transform_broadcaster.h"

namespace ros2_learning_tf2
{

class StaticFrameBroadcaster : public rclcpp::Node
{
public:
  explicit StaticFrameBroadcaster(const rclcpp::NodeOptions & options = rclcpp::NodeOptions());
  virtual ~StaticFrameBroadcaster() = default;

private:
  std::shared_ptr<tf2_ros::StaticTransformBroadcaster> broadcaster_;
};

}  // namespace ros2_learning_tf2
```

#### 2. `include/ros2_learning_tf2/dynamic_frame_broadcaster.hpp`
```cpp
#pragma once

#include <chrono>
#include <memory>
#include "rclcpp/rclcpp.hpp"
#include "geometry_msgs/msg/transform_stamped.hpp"
#include "tf2_ros/transform_broadcaster.h"

namespace ros2_learning_tf2
{

class DynamicFrameBroadcaster : public rclcpp::Node
{
public:
  explicit DynamicFrameBroadcaster(const rclcpp::NodeOptions & options = rclcpp::NodeOptions());
  virtual ~DynamicFrameBroadcaster() = default;

private:
  void broadcast_transform();

  size_t step_;
  std::unique_ptr<tf2_ros::TransformBroadcaster> broadcaster_;
  rclcpp::TimerBase::SharedPtr timer_;
};

}  // namespace ros2_learning_tf2
```

#### 3. `include/ros2_learning_tf2/sensor_coordinate_listener.hpp`
```cpp
#pragma once

#include <chrono>
#include <memory>
#include "rclcpp/rclcpp.hpp"
#include "geometry_msgs/msg/transform_stamped.hpp"
#include "tf2/exceptions.h"
#include "tf2_ros/transform_listener.h"
#include "tf2_ros/buffer.h"

namespace ros2_learning_tf2
{

class SensorCoordinateListener : public rclcpp::Node
{
public:
  explicit SensorCoordinateListener(const rclcpp::NodeOptions & options = rclcpp::NodeOptions());
  virtual ~SensorCoordinateListener() = default;

private:
  void lookup_and_transform();

  std::unique_ptr<tf2_ros::Buffer> tf_buffer_;
  std::shared_ptr<tf2_ros::TransformListener> tf_listener_{nullptr};
  rclcpp::TimerBase::SharedPtr timer_;
};

}  // namespace ros2_learning_tf2
```

---

## ⚙️ Stage 4: Package Metadata & Build Configuration

### Step 4.1: `package.xml`
Create/edit `package.xml`:
```bash
gedit ~/ros2_basics_ws/src/ros2_learning_tf2/package.xml &
```

Paste content:
```xml
<?xml version="1.0"?>
<?xml-model href="http://download.ros.org/schema/package_format3.xsd" schematypens="http://www.w3.org/2001/XMLSchema"?>
<package format="3">
  <name>ros2_learning_tf2</name>
  <version>1.0.0</version>
  <description>Lesson 07: ROS 2 TF2 Transform Tree, Coordinate Frames, and RViz2 Visualization (Python &amp; C++)</description>
  <maintainer email="rahul.r.joshua123@gmail.com">Rahul Ramasamy</maintainer>
  <license>MIT</license>
  <author email="rahul.r.joshua123@gmail.com">Rahul Ramasamy</author>

  <buildtool_depend>ament_cmake</buildtool_depend>
  <buildtool_depend>ament_cmake_python</buildtool_depend>

  <depend>rclcpp</depend>
  <depend>rclpy</depend>
  <depend>geometry_msgs</depend>
  <depend>tf2</depend>
  <depend>tf2_ros</depend>
  <depend>tf2_geometry_msgs</depend>
  <depend>robot_state_publisher</depend>
  <depend>rviz2</depend>

  <export>
    <build_type>ament_cmake</build_type>
  </export>
</package>
```

---

### Step 4.2: `CMakeLists.txt`
Create/edit `CMakeLists.txt`:
```bash
gedit ~/ros2_basics_ws/src/ros2_learning_tf2/CMakeLists.txt &
```

Paste content:
```cmake
cmake_minimum_required(VERSION 3.8)
project(ros2_learning_tf2)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(ament_cmake_python REQUIRED)
find_package(rclcpp REQUIRED)
find_package(rclpy REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(tf2 REQUIRED)
find_package(tf2_ros REQUIRED)
find_package(tf2_geometry_msgs REQUIRED)

include_directories(include)

# Install Python package module
ament_python_install_package(${PROJECT_NAME})

# Install Python executables
install(PROGRAMS
  ${PROJECT_NAME}/static_frame_broadcaster.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME static_frame_broadcaster
)
install(PROGRAMS
  ${PROJECT_NAME}/static_frame_broadcaster.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME static_frame_broadcaster_py
)

install(PROGRAMS
  ${PROJECT_NAME}/dynamic_frame_broadcaster.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME dynamic_frame_broadcaster
)
install(PROGRAMS
  ${PROJECT_NAME}/dynamic_frame_broadcaster.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME dynamic_frame_broadcaster_py
)

install(PROGRAMS
  ${PROJECT_NAME}/sensor_coordinate_listener.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME sensor_coordinate_listener
)
install(PROGRAMS
  ${PROJECT_NAME}/sensor_coordinate_listener.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME sensor_coordinate_listener_py
)

# Optional / Challenge Solutions (built automatically if solutions/ files are present)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/solutions/camera_frame_broadcaster.py")
  install(PROGRAMS
    solutions/camera_frame_broadcaster.py
    DESTINATION lib/${PROJECT_NAME}
    RENAME camera_frame_broadcaster
  )
  install(PROGRAMS
    solutions/camera_frame_broadcaster.py
    DESTINATION lib/${PROJECT_NAME}
    RENAME camera_frame_broadcaster_py
  )
endif()

# C++ Executables
add_executable(static_frame_broadcaster_cpp src/static_frame_broadcaster.cpp)
ament_target_dependencies(static_frame_broadcaster_cpp
  rclcpp
  geometry_msgs
  tf2
  tf2_ros
)

add_executable(dynamic_frame_broadcaster_cpp src/dynamic_frame_broadcaster.cpp)
ament_target_dependencies(dynamic_frame_broadcaster_cpp
  rclcpp
  geometry_msgs
  tf2
  tf2_ros
)

add_executable(sensor_coordinate_listener_cpp src/sensor_coordinate_listener.cpp)
ament_target_dependencies(sensor_coordinate_listener_cpp
  rclcpp
  geometry_msgs
  tf2
  tf2_ros
  tf2_geometry_msgs
)

# Install core C++ executables
install(TARGETS
  static_frame_broadcaster_cpp
  dynamic_frame_broadcaster_cpp
  sensor_coordinate_listener_cpp
  DESTINATION lib/${PROJECT_NAME}
)

# Optional / Challenge C++ Executable
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/solutions/camera_frame_broadcaster.cpp")
  add_executable(camera_frame_broadcaster_cpp solutions/camera_frame_broadcaster.cpp)
  ament_target_dependencies(camera_frame_broadcaster_cpp
    rclcpp
    geometry_msgs
    tf2
    tf2_ros
  )
  install(TARGETS
    camera_frame_broadcaster_cpp
    DESTINATION lib/${PROJECT_NAME}
  )
endif()

# Install asset directories
install(DIRECTORY
  launch
  urdf
  rviz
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
colcon build --symlink-install --packages-select ros2_learning_tf2
source install/setup.bash
```

---

## 🚀 Stage 6: Running & Verifying Transforms

> [!IMPORTANT] Multi-Terminal Broadcaster & Listener Architecture
> In TF2, `sensor_coordinate_listener` (Terminal 3) and `tf2_echo` (Terminal 4) are **listeners** (consumers); they do **not** generate transforms.
> For the listener to resolve frames, the broadcasters must be actively running in parallel:
> - **Terminal 1** (`static_frame_broadcaster`): Publishes the static `robot_base` $\to$ `laser_sensor` transform.
> - **Terminal 2** (`dynamic_frame_broadcaster`): Publishes the dynamic `world` $\to$ `robot_base` transform.
> Keep Terminals 1 and 2 open and running simultaneously before executing the commands in Terminals 3 and 4!

### Scenario A: Running Broadcasters & Listener (Python or C++)
You can choose pure Python or pure C++ pipelines, or mix and match transparently:

#### Terminal 1 — Option A: Static Broadcaster (Python)
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_tf2 static_frame_broadcaster
```

#### Terminal 1 — Option B: Static Broadcaster (C++)
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_tf2 static_frame_broadcaster_cpp
```

#### Terminal 2 — Option A: Dynamic Broadcaster (Python)
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_tf2 dynamic_frame_broadcaster
```

#### Terminal 2 — Option B: Dynamic Broadcaster (C++)
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_tf2 dynamic_frame_broadcaster_cpp
```

#### Terminal 3 — Option A: Sensor Coordinate Listener (Python)
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_tf2 sensor_coordinate_listener
```

#### Terminal 3 — Option B: Sensor Coordinate Listener (C++)
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_tf2 sensor_coordinate_listener_cpp
```

---

### Scenario B: Inspecting the TF Tree with Official CLI Tools
In **Terminal 4**:

#### Echo Real-Time Transform (robot_base -> laser_sensor)
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run tf2_ros tf2_echo robot_base laser_sensor
```

#### Echo Global Transform (world -> laser_sensor)
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run tf2_ros tf2_echo world laser_sensor
```

#### Monitor Frame Broadcast Frequencies
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run tf2_ros tf2_monitor
```

#### Generate PDF Diagram of TF Tree
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run tf2_tools view_frames
```

#### View Generated Frame Diagram

##### Option A: Open PDF in GUI Document Viewer
```bash
evince frames.pdf &
```

##### Option B: Inspect World to Robot Base Transform via CLI (Headless / Docker)
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run tf2_ros tf2_echo world robot_base
```

##### Option C: Inspect Robot Base to Laser Sensor Transform via CLI (Headless / Docker)
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run tf2_ros tf2_echo robot_base laser_sensor
```

---

### Scenario C: Visualizing SimpleBot in RViz2

#### Option A: Launch SimpleBot with 3D RViz2 GUI
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 launch ros2_learning_tf2 view_simplebot.launch.py use_rviz:=true
```

#### Option B: Launch SimpleBot Headless (No GUI)
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 launch ros2_learning_tf2 view_simplebot.launch.py use_rviz:=false
```

---

## ❓ Stage 7: Questions & Challenge Exercises

### Conceptual Review Questions
1. **Why does TF2 separate `/tf` and `/tf_static` topics?**
   - *Answer:* Dynamic transforms change continuously at high rates (e.g. 10–100 Hz), requiring `transient_local` or volatile streaming. Static transforms never change; publishing them once with latching QoS on `/tf_static` saves substantial DDS network bandwidth.
2. **What happens if a node queries `lookup_transform` for a timestamp that hasn't arrived yet?**
   - *Answer:* It throws an extrapolation or lookup exception (`tf2::ExtrapolationException` / `TransformException`). Using `tf2::TimePointZero` requests the latest available transform in the buffer.
3. **What coordinate convention does ROS 2 use?**
   - *Answer:* REP 103 standard: X-forward (red), Y-left (green), Z-up (blue).

### Challenge: Static Camera Frame Broadcaster
Implement `CameraFrameBroadcaster` adding a camera sensor link (`camera_link`) bolted to `robot_base`:
- Translation: `x=0.10`, `y=0.00`, `z=0.45` meters.
- Rotation: pitch downward by 0.2 radians (~11.5 degrees) around the Y-axis.

#### 📐 Mathematical Foundations: Pitch Rotation to Quaternion
In 3D robotics, orientations are represented as unit quaternions $\mathbf{q} = [q_x, q_y, q_z, q_w]$ to prevent gimbal lock.
For a pure pitch rotation of angle $\theta$ around the Y-axis:
$$q_x = 0$$
$$q_y = \sin\left(\frac{\theta}{2}\right)$$
$$q_z = 0$$
$$q_w = \cos\left(\frac{\theta}{2}\right)$$
For $\theta = 0.2$ radians:
- $\frac{\theta}{2} = 0.1$ rad
- $q_y = \sin(0.1) \approx 0.099833$
- $q_w = \cos(0.1) \approx 0.995004$

Alternatively, in C++ using `tf2::Quaternion`:
```cpp
tf2::Quaternion q;
q.setRPY(0.0, 0.2, 0.0);  // roll=0, pitch=0.2, yaw=0
t.transform.rotation.x = q.x();
t.transform.rotation.y = q.y();
t.transform.rotation.z = q.z();
t.transform.rotation.w = q.w();
```
And in Python using `math`:
```python
import math
pitch = 0.2
t.transform.rotation.y = math.sin(pitch / 2.0)
t.transform.rotation.w = math.cos(pitch / 2.0)
```

---

## 💡 Stage 8: Challenge Solution Reference

The solution is provided in both **Python** (`solutions/camera_frame_broadcaster.py`) and **C++** (`solutions/camera_frame_broadcaster.cpp`).

### 1. Python Solution (`solutions/camera_frame_broadcaster.py`)

Create the Python solution file:
```bash
touch ~/ros2_basics_ws/src/ros2_learning_tf2/solutions/camera_frame_broadcaster.py
chmod +x ~/ros2_basics_ws/src/ros2_learning_tf2/solutions/camera_frame_broadcaster.py
gedit ~/ros2_basics_ws/src/ros2_learning_tf2/solutions/camera_frame_broadcaster.py &
```

Paste complete Python code:
```python
#!/usr/bin/env python3
"""
Solution to Lesson 07 Challenge:
Camera Frame Broadcaster (Python).

Author: Rahul Ramasamy
"""

import math
import rclpy
from rclpy.executors import ExternalShutdownException
from rclpy.node import Node
from geometry_msgs.msg import TransformStamped
from tf2_ros.static_transform_broadcaster import StaticTransformBroadcaster


class CameraFrameBroadcaster(Node):
    def __init__(self):
        super().__init__('camera_frame_broadcaster')
        self._broadcaster = StaticTransformBroadcaster(self)

        pitch = 0.2  # ~11.5 degrees downward pitch

        t = TransformStamped()
        t.header.stamp = self.get_clock().now().to_msg()
        t.header.frame_id = 'robot_base'
        t.child_frame_id = 'camera_link'

        t.transform.translation.x = 0.10
        t.transform.translation.y = 0.0
        t.transform.translation.z = 0.45

        t.transform.rotation.x = 0.0
        t.transform.rotation.y = math.sin(pitch / 2.0)
        t.transform.rotation.z = 0.0
        t.transform.rotation.w = math.cos(pitch / 2.0)

        self._broadcaster.sendTransform(t)
        self.get_logger().info(
            f"Published STATIC camera transform (Python): '{t.header.frame_id}' -> '{t.child_frame_id}' "
            f"(z={t.transform.translation.z}m, pitch={pitch} rad)"
        )


def main(args=None):
    rclpy.init(args=args)
    node = CameraFrameBroadcaster()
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

### 2. C++ Solution (`solutions/camera_frame_broadcaster.cpp`)

Header file: [`include/ros2_learning_tf2/camera_frame_broadcaster.hpp`](include/ros2_learning_tf2/camera_frame_broadcaster.hpp):
```cpp
#pragma once

#include <memory>
#include "rclcpp/rclcpp.hpp"
#include "geometry_msgs/msg/transform_stamped.hpp"
#include "tf2_ros/static_transform_broadcaster.h"

namespace ros2_learning_tf2
{

class CameraFrameBroadcaster : public rclcpp::Node
{
public:
  explicit CameraFrameBroadcaster(const rclcpp::NodeOptions & options = rclcpp::NodeOptions());
  virtual ~CameraFrameBroadcaster() = default;

private:
  std::shared_ptr<tf2_ros::StaticTransformBroadcaster> broadcaster_;
};

}  // namespace ros2_learning_tf2
```

Create implementation file:
```bash
touch ~/ros2_basics_ws/src/ros2_learning_tf2/solutions/camera_frame_broadcaster.cpp
gedit ~/ros2_basics_ws/src/ros2_learning_tf2/solutions/camera_frame_broadcaster.cpp &
```

Paste complete C++ implementation:
```cpp
/**
 * @file camera_frame_broadcaster.cpp
 * @brief Solution to Lesson 07 Challenge in C++: Camera Frame Broadcaster
 * @author Rahul Ramasamy
 */

#include <cmath>
#include "ros2_learning_tf2/camera_frame_broadcaster.hpp"

namespace ros2_learning_tf2
{

CameraFrameBroadcaster::CameraFrameBroadcaster(const rclcpp::NodeOptions & options)
: Node("camera_frame_broadcaster", options)
{
  broadcaster_ = std::make_shared<tf2_ros::StaticTransformBroadcaster>(this);

  double pitch = 0.2;  // ~11.5 deg pitch downward

  geometry_msgs::msg::TransformStamped t;
  t.header.stamp = this->get_clock()->now();
  t.header.frame_id = "robot_base";
  t.child_frame_id = "camera_link";

  t.transform.translation.x = 0.10;
  t.transform.translation.y = 0.0;
  t.transform.translation.z = 0.45;

  t.transform.rotation.x = 0.0;
  t.transform.rotation.y = std::sin(pitch / 2.0);
  t.transform.rotation.z = 0.0;
  t.transform.rotation.w = std::cos(pitch / 2.0);

  broadcaster_->sendTransform(t);

  RCLCPP_INFO(this->get_logger(),
    "Published STATIC camera transform (C++): '%s' -> '%s' (z=%.2f m, pitch=%.2f rad)",
    t.header.frame_id.c_str(), t.child_frame_id.c_str(), t.transform.translation.z, pitch);
}

}  // namespace ros2_learning_tf2

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<ros2_learning_tf2::CameraFrameBroadcaster>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
```

---

### 3. Execution & Verification

#### Terminal 1 — Option A: Run Camera Frame Broadcaster (Python)
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_tf2 camera_frame_broadcaster
```

#### Terminal 1 — Option B: Run Camera Frame Broadcaster (C++)
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_tf2 camera_frame_broadcaster_cpp
```

#### Terminal 2: Verify Camera Frame Transform
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run tf2_ros tf2_echo robot_base camera_link
```

Expected output:
```text
At time 0.0
- Translation: [0.100, 0.000, 0.450]
- Rotation: in Quaternion (xyzw) [0.000, 0.100, 0.000, 0.995]
- Rotation: in RPY (radian) [0.000, 0.200, 0.000]
- Rotation: in RPY (degree) [0.000, 11.459, 0.000]
```

For complete documentation and explanations, see [solutions/README.md](solutions/README.md).

---

## 🛠️ Stage 9: Troubleshooting Guide

| Issue | Cause | Resolution |
|---|---|---|
| `Invalid frame ID "laser_sensor" passed to canTransform - frame does not exist` | Broadcasters in Terminal 1 (`static_frame_broadcaster`) and/or Terminal 2 (`dynamic_frame_broadcaster`) are not running. | Keep Terminal 1 and Terminal 2 running simultaneously before running `sensor_coordinate_listener` or `tf2_echo`. |
| `Transform lookup waiting: ... does not exist` | Broadcaster node not running or initial buffer populating delay. | Ensure broadcasters are actively running in separate terminals; wait 0.5s for buffer to fill. |
| `ExtrapolationException: Lookup would require extrapolation into the future` | Client timestamp ahead of broadcaster clock. | Use `tf2::TimePointZero` or wait with timeout: `tf_buffer.canTransform(..., timeout)`. |
| RViz shows "No transform from [frame] to [fixed_frame]" | Fixed frame in Global Options is not connected in TF tree. | Set Fixed Frame in RViz to `world` or `robot_base`. |

---

## 🔄 Stage 10: Curriculum Flow: Transition to Lesson 08

```mermaid
flowchart LR
    L7["Lesson 07: TF2 & URDF\n(Spatial Transforms & Kinematic Trees)"] -->|Custom Data Contracts| L8["Lesson 08: Custom Interfaces\n(msg, srv, action Definitions)"]
```

> **Why Custom Interfaces?** Standard types like `std_msgs/String` or `geometry_msgs/Twist` cannot express complex robotics domains like battery telemetry, multi-field status, or navigation goals.
>
> In **Lesson 08**, you will learn **ROS 2 Custom Interfaces**—defining robust IDL data contracts (`.msg`, `.srv`, `.action`) and generating strongly-typed Python and C++ bindings!

- ⬅️ **Previous Lesson:** [Lesson 06: Python Launch Systems](../ros2_learning_launch/README.md)
- ➡️ **Next Lesson:** [Lesson 08: Custom ROS 2 Interfaces](../ros2_learning_interfaces/README.md)
