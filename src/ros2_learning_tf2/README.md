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
  └── base_footprint (2D ground projection frame at z = 0.0 m)
        └── robot_base (Symmetric diff-drive chassis: 0.42 x 0.28 m, axle at z = +0.08 m)
              ├── left_wheel (Continuous joint, radius 0.08 m, y = +0.166 m, z = 0.0 m)
              ├── right_wheel (Continuous joint, radius 0.08 m, y = -0.166 m, z = 0.0 m)
              ├── front_caster_wheel (Fixed support caster, x = +0.16 m, z = -0.055 m)
              ├── rear_caster_wheel (Fixed support caster, x = -0.16 m, z = -0.055 m)
              ├── laser_sensor (Centered 360-deg LiDAR turret: x = 0.0 m, z = +0.08 m)
              ├── imu_link (Front-deck IMU module: x = +0.115 m, z = +0.08 m)
              └── camera_link (Upper-front stereo camera bar: x = +0.222 m, z = +0.062 m)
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
*What this checks:* Confirms that ROS 2 Humble is installed and finds the folder where the `tf2_ros` transform package lives.

*Expected Output:* Prints the ROS 2 installation directory:
```text
/opt/ros/humble
```

---

## 📁 Stage 2: Package Creation & Directory Setup

Create the unified package inside `~/ros2_basics_ws/src`:

```bash
source /opt/ros/humble/setup.bash
mkdir -p ~/ros2_basics_ws/src
cd ~/ros2_basics_ws/src
ros2 pkg create --build-type ament_cmake ros2_learning_tf2 --dependencies rclcpp rclpy geometry_msgs tf2 tf2_ros tf2_geometry_msgs
```
*What this runs:* Creates a brand-new ROS 2 C++/Python package folder named `ros2_learning_tf2` with its starter `package.xml`, `CMakeLists.txt`, `src/`, and `include/` directories pre-wired to TF2 dependencies.

*Expected Output:* Prints the package configuration summary and lists the generated folders/files:
```text
going to create a new package
package name: ros2_learning_tf2
...
creating folder ./ros2_learning_tf2
creating ./ros2_learning_tf2/package.xml
creating ./ros2_learning_tf2/CMakeLists.txt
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

Add the module header to `ros2_learning_tf2/__init__.py`:
```python
"""
Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
"""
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
│   ├── simple.rviz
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
Lesson 07: Static Frame Broadcaster
Publishes a permanent, unchanging transform between 'robot_base' and 'laser_sensor'.
Mount position: 0.20m forward (x), 0.0m sideways (y), 0.15m up (z).

Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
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

        # Laser sensor position relative to robot base
        transform.transform.translation.x = 0.20
        transform.transform.translation.y = 0.0
        transform.transform.translation.z = 0.15

        # Identity rotation (0 degrees yaw, pitch, roll)
        transform.transform.rotation.x = 0.0
        transform.transform.rotation.y = 0.0
        transform.transform.rotation.z = 0.0
        transform.transform.rotation.w = 1.0

        self._broadcaster.sendTransform(transform)
        self.get_logger().info(
            f"Published STATIC transform: '{transform.header.frame_id}' -> '{transform.child_frame_id}' "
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
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#include "ros2_learning_tf2/static_frame_broadcaster.hpp"

namespace ros2_learning_tf2
{

StaticFrameBroadcaster::StaticFrameBroadcaster(const rclcpp::NodeOptions & options)
: Node("static_frame_broadcaster", options)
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

}  // namespace ros2_learning_tf2

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<ros2_learning_tf2::StaticFrameBroadcaster>();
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
Lesson 07: Dynamic Frame Broadcaster
Publishes a time-varying transform between 'world' and 'robot_base'
simulating a robot driving forward in 2D space.

Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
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

        # Broadcast at 10 Hz
        self.timer = self.create_timer(0.1, self._broadcast_transform)
        self.get_logger().info("Dynamic TF broadcaster active: broadcasting 'world' -> 'robot_base' @ 10 Hz")

    def _broadcast_transform(self):
        self.step += 1
        t = self.step * 0.1

        # Simulate robot moving forward along X-axis with subtle yaw oscillation
        x_pos = 0.2 * t
        yaw = 0.1 * math.sin(t)

        transform = TransformStamped()
        transform.header.stamp = self.get_clock().now().to_msg()
        transform.header.frame_id = 'world'
        transform.child_frame_id = 'robot_base'

        transform.transform.translation.x = round(x_pos, 3)
        transform.transform.translation.y = round(0.5 * math.sin(t * 0.5), 3)
        transform.transform.translation.z = 0.0

        # Convert Euler yaw to quaternion (x=0, y=0, z=sin(yaw/2), w=cos(yaw/2))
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
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#include "ros2_learning_tf2/dynamic_frame_broadcaster.hpp"

using namespace std::chrono_literals;

namespace ros2_learning_tf2
{

DynamicFrameBroadcaster::DynamicFrameBroadcaster(const rclcpp::NodeOptions & options)
: Node("dynamic_frame_broadcaster", options), step_(0)
{
  broadcaster_ = std::make_unique<tf2_ros::TransformBroadcaster>(*this);

  timer_ = this->create_wall_timer(
    100ms, std::bind(&DynamicFrameBroadcaster::broadcast_transform, this));

  RCLCPP_INFO(this->get_logger(),
    "Dynamic TF broadcaster active (C++): broadcasting 'world' -> 'robot_base' @ 10 Hz");
}

void DynamicFrameBroadcaster::broadcast_transform()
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

}  // namespace ros2_learning_tf2

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<ros2_learning_tf2::DynamicFrameBroadcaster>();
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
Lesson 07: Sensor Coordinate Listener
Listens to the TF2 tree and transforms a point measured in 'laser_sensor' coordinates
into 'robot_base' coordinates and 'world' coordinates.

Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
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

        # Query transform every 1.0 second
        self.timer = self.create_timer(1.0, self._lookup_and_transform)
        self.get_logger().info("SensorCoordinateListener ready. Listening for 'world' <-> 'laser_sensor' transforms...")

    def _lookup_and_transform(self):
        # Simulated obstacle detected 1.50 meters directly in front of the laser sensor
        obstacle_in_laser_x = 1.50
        obstacle_in_laser_y = 0.0

        try:
            # 1. Lookup transform from 'world' to 'laser_sensor'
            tf_world_to_laser = self.tf_buffer.lookup_transform(
                'world',
                'laser_sensor',
                rclpy.time.Time(),
                timeout=Duration(seconds=0.2)
            )

            # Extract translation of laser relative to world
            laser_world_x = tf_world_to_laser.transform.translation.x
            laser_world_y = tf_world_to_laser.transform.translation.y

            # 2. Lookup transform from 'robot_base' to 'laser_sensor'
            tf_base_to_laser = self.tf_buffer.lookup_transform(
                'robot_base',
                'laser_sensor',
                rclpy.time.Time(),
                timeout=Duration(seconds=0.2)
            )
            laser_base_x = tf_base_to_laser.transform.translation.x

            # Compute obstacle position in robot_base frame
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
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#include "ros2_learning_tf2/sensor_coordinate_listener.hpp"
#include "tf2/time.h"

using namespace std::chrono_literals;

namespace ros2_learning_tf2
{

SensorCoordinateListener::SensorCoordinateListener(const rclcpp::NodeOptions & options)
: Node("sensor_coordinate_listener", options)
{
  tf_buffer_ = std::make_unique<tf2_ros::Buffer>(this->get_clock());
  tf_listener_ = std::make_shared<tf2_ros::TransformListener>(*tf_buffer_);

  timer_ = this->create_wall_timer(
    1s, std::bind(&SensorCoordinateListener::lookup_and_transform, this));

  RCLCPP_INFO(this->get_logger(),
    "SensorCoordinateListener ready (C++). Listening for 'world' <-> 'laser_sensor' transforms...");
}

void SensorCoordinateListener::lookup_and_transform()
{
  double obstacle_in_laser_x = 1.50;
  double obstacle_in_laser_y = 0.0;

  try {
    // 1. Lookup transform from 'world' to 'laser_sensor'
    geometry_msgs::msg::TransformStamped tf_world_to_laser =
      tf_buffer_->lookupTransform("world", "laser_sensor", tf2::TimePointZero, tf2::durationFromSec(0.2));

    double laser_world_x = tf_world_to_laser.transform.translation.x;
    double laser_world_y = tf_world_to_laser.transform.translation.y;

    // 2. Lookup transform from 'robot_base' to 'laser_sensor'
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

}  // namespace ros2_learning_tf2

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<ros2_learning_tf2::SensorCoordinateListener>();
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
  SimpleBot: Two-Wheel Differential-Drive Robot Model for TF2 & URDF Learning
  Author: Rahul Ramasamy
  Email: rahul.r.joshua123@gmail.com
  GitHub: https://github.com/rahul-r-joshua
  Portfolio: https://rahul-r-joshua.github.io/portfolio/
  Curriculum: ROS 2 Robotics Learning Lab - Level 1: ROS 2 Fundamentals

  TF Tree Structure (ground plane at z = 0.0):
  world
    └── base_footprint          (2D ground projection frame at z = 0.0)
          └── robot_base        (wheel-axle center frame at z = +0.08 above floor)
                ├── left_wheel          (drive wheel at x = 0.0, y = +0.166, z = 0.0)
                ├── right_wheel         (drive wheel at x = 0.0, y = -0.166, z = 0.0)
                ├── front_caster_wheel  (front caster at x = +0.16, z = -0.055)
                ├── rear_caster_wheel   (rear caster at x = -0.16, z = -0.055)
                ├── laser_sensor        (center 360-deg LiDAR turret at x = 0.0, z = +0.08)
                ├── imu_link            (front-deck IMU module at x = +0.115, z = +0.08)
                └── camera_link         (upper-front stereo camera at x = +0.222, z = +0.062)
-->
<robot name="simplebot">

  <!-- Materials for RViz visualization (primary link color placed as visual[0] for RViz2 compatibility) -->
  <material name="chassis_blue">
    <color rgba="0.12 0.42 0.92 1.0"/>
  </material>

  <material name="deck_slate">
    <color rgba="0.26 0.29 0.35 1.0"/>
  </material>

  <material name="wheel_black">
    <color rgba="0.10 0.11 0.13 1.0"/>
  </material>

  <material name="hub_silver">
    <color rgba="0.80 0.83 0.88 1.0"/>
  </material>

  <material name="accent_cyan">
    <color rgba="0.00 0.85 1.00 1.0"/>
  </material>

  <material name="sensor_red">
    <color rgba="0.90 0.16 0.16 1.0"/>
  </material>

  <material name="camera_grey">
    <color rgba="0.68 0.72 0.78 1.0"/>
  </material>

  <material name="imu_green">
    <color rgba="0.12 0.70 0.42 1.0"/>
  </material>

  <!-- Ground Footprint Reference Frame (2D floor projection at z = 0.0) -->
  <link name="base_footprint"/>

  <joint name="base_joint" type="fixed">
    <parent link="base_footprint"/>
    <child link="robot_base"/>
    <origin xyz="0.0 0.0 0.08" rpy="0 0 0"/>
  </joint>

  <!-- Base Link / Symmetric Differential-Drive Chassis (axle center z = 0.08 above base_footprint, top deck z = 0.16 above floor) -->
  <link name="robot_base">
    <!-- Main cobalt-blue chassis body (primary visual) -->
    <visual>
      <origin xyz="0.0 0.0 0.032" rpy="0 0 0"/>
      <geometry>
        <box size="0.42 0.28 0.076"/>
      </geometry>
      <material name="chassis_blue"/>
    </visual>
    <!-- Lower gunmetal belly pan -->
    <visual>
      <origin xyz="0.0 0.0 -0.018" rpy="0 0 0"/>
      <geometry>
        <box size="0.40 0.26 0.024"/>
      </geometry>
      <material name="deck_slate"/>
    </visual>
    <!-- Top sensor mounting plate (top surface at z = +0.08 above robot_base = 0.16 above floor) -->
    <visual>
      <origin xyz="0.0 0.0 0.075" rpy="0 0 0"/>
      <geometry>
        <box size="0.40 0.26 0.010"/>
      </geometry>
      <material name="deck_slate"/>
    </visual>
    <!-- Left & right wheel drive axle shafts -->
    <visual>
      <origin xyz="0.0 0.145 0.0" rpy="1.57079632679 0 0"/>
      <geometry>
        <cylinder radius="0.012" length="0.024"/>
      </geometry>
      <material name="hub_silver"/>
    </visual>
    <visual>
      <origin xyz="0.0 -0.145 0.0" rpy="1.57079632679 0 0"/>
      <geometry>
        <cylinder radius="0.012" length="0.024"/>
      </geometry>
      <material name="hub_silver"/>
    </visual>
    <!-- Front bumper trim & dual cyan LED headlights (+X front) -->
    <visual>
      <origin xyz="0.212 0.0 0.020" rpy="0 0 0"/>
      <geometry>
        <box size="0.008 0.12 0.014"/>
      </geometry>
      <material name="hub_silver"/>
    </visual>
    <visual>
      <origin xyz="0.212 0.095 0.020" rpy="0 0 0"/>
      <geometry>
        <box size="0.008 0.036 0.012"/>
      </geometry>
      <material name="accent_cyan"/>
    </visual>
    <visual>
      <origin xyz="0.212 -0.095 0.020" rpy="0 0 0"/>
      <geometry>
        <box size="0.008 0.036 0.012"/>
      </geometry>
      <material name="accent_cyan"/>
    </visual>
    <!-- Rear taillight housing & red status strip (-X rear) -->
    <visual>
      <origin xyz="-0.212 0.0 0.032" rpy="0 0 0"/>
      <geometry>
        <box size="0.006 0.16 0.020"/>
      </geometry>
      <material name="deck_slate"/>
    </visual>
    <visual>
      <origin xyz="-0.215 0.0 0.032" rpy="0 0 0"/>
      <geometry>
        <box size="0.004 0.12 0.008"/>
      </geometry>
      <material name="sensor_red"/>
    </visual>
    <collision>
      <origin xyz="0.0 0.0 0.025" rpy="0 0 0"/>
      <geometry>
        <box size="0.42 0.28 0.11"/>
      </geometry>
    </collision>
  </link>

  <!-- Left Drive Wheel (axle z = 0.0 relative to robot_base, bottom touches floor z = 0.0) -->
  <link name="left_wheel">
    <visual>
      <origin xyz="0 0 0" rpy="1.57079632679 0 0"/>
      <geometry>
        <cylinder radius="0.080" length="0.042"/>
      </geometry>
      <material name="wheel_black"/>
    </visual>
    <visual>
      <origin xyz="0 0 0" rpy="1.57079632679 0 0"/>
      <geometry>
        <cylinder radius="0.048" length="0.044"/>
      </geometry>
      <material name="hub_silver"/>
    </visual>
    <visual>
      <origin xyz="0 0 0" rpy="1.57079632679 0 0"/>
      <geometry>
        <cylinder radius="0.018" length="0.047"/>
      </geometry>
      <material name="deck_slate"/>
    </visual>
    <collision>
      <origin xyz="0 0 0" rpy="1.57079632679 0 0"/>
      <geometry>
        <cylinder radius="0.080" length="0.042"/>
      </geometry>
    </collision>
  </link>

  <joint name="left_wheel_joint" type="continuous">
    <parent link="robot_base"/>
    <child link="left_wheel"/>
    <origin xyz="0.0 0.166 0.0" rpy="0 0 0"/>
    <axis xyz="0 1 0"/>
  </joint>

  <!-- Right Drive Wheel (axle z = 0.0 relative to robot_base, bottom touches floor z = 0.0) -->
  <link name="right_wheel">
    <visual>
      <origin xyz="0 0 0" rpy="1.57079632679 0 0"/>
      <geometry>
        <cylinder radius="0.080" length="0.042"/>
      </geometry>
      <material name="wheel_black"/>
    </visual>
    <visual>
      <origin xyz="0 0 0" rpy="1.57079632679 0 0"/>
      <geometry>
        <cylinder radius="0.048" length="0.044"/>
      </geometry>
      <material name="hub_silver"/>
    </visual>
    <visual>
      <origin xyz="0 0 0" rpy="1.57079632679 0 0"/>
      <geometry>
        <cylinder radius="0.018" length="0.047"/>
      </geometry>
      <material name="deck_slate"/>
    </visual>
    <collision>
      <origin xyz="0 0 0" rpy="1.57079632679 0 0"/>
      <geometry>
        <cylinder radius="0.080" length="0.042"/>
      </geometry>
    </collision>
  </link>

  <joint name="right_wheel_joint" type="continuous">
    <parent link="robot_base"/>
    <child link="right_wheel"/>
    <origin xyz="0.0 -0.166 0.0" rpy="0 0 0"/>
    <axis xyz="0 1 0"/>
  </joint>

  <!-- Front Support Caster Wheel (visual[0] uses hub_silver, bottom touches floor z = 0.0) -->
  <link name="front_caster_wheel">
    <visual>
      <origin xyz="0 0 0" rpy="0 0 0"/>
      <geometry>
        <sphere radius="0.025"/>
      </geometry>
      <material name="hub_silver"/>
    </visual>
    <visual>
      <origin xyz="0 0 0.020" rpy="0 0 0"/>
      <geometry>
        <cylinder radius="0.020" length="0.016"/>
      </geometry>
      <material name="deck_slate"/>
    </visual>
    <collision>
      <origin xyz="0 0 0" rpy="0 0 0"/>
      <geometry>
        <sphere radius="0.025"/>
      </geometry>
    </collision>
  </link>

  <joint name="front_caster_joint" type="fixed">
    <parent link="robot_base"/>
    <child link="front_caster_wheel"/>
    <origin xyz="0.16 0.0 -0.055" rpy="0 0 0"/>
  </joint>

  <!-- Rear Support Caster Wheel (visual[0] uses hub_silver, bottom touches floor z = 0.0) -->
  <link name="rear_caster_wheel">
    <visual>
      <origin xyz="0 0 0" rpy="0 0 0"/>
      <geometry>
        <sphere radius="0.025"/>
      </geometry>
      <material name="hub_silver"/>
    </visual>
    <visual>
      <origin xyz="0 0 0.020" rpy="0 0 0"/>
      <geometry>
        <cylinder radius="0.020" length="0.016"/>
      </geometry>
      <material name="deck_slate"/>
    </visual>
    <collision>
      <origin xyz="0 0 0" rpy="0 0 0"/>
      <geometry>
        <sphere radius="0.025"/>
      </geometry>
    </collision>
  </link>

  <joint name="rear_caster_joint" type="fixed">
    <parent link="robot_base"/>
    <child link="rear_caster_wheel"/>
    <origin xyz="-0.16 0.0 -0.055" rpy="0 0 0"/>
  </joint>

  <!-- Center 360-deg 2D LiDAR Turret (visual[0] uses sensor_red, center x = 0.0, top deck z = +0.08) -->
  <link name="laser_sensor">
    <visual>
      <origin xyz="0 0 0.034" rpy="0 0 0"/>
      <geometry>
        <cylinder radius="0.045" length="0.032"/>
      </geometry>
      <material name="sensor_red"/>
    </visual>
    <visual>
      <origin xyz="0 0 0.009" rpy="0 0 0"/>
      <geometry>
        <cylinder radius="0.056" length="0.018"/>
      </geometry>
      <material name="deck_slate"/>
    </visual>
    <visual>
      <origin xyz="0 0 0.0535" rpy="0 0 0"/>
      <geometry>
        <cylinder radius="0.047" length="0.007"/>
      </geometry>
      <material name="deck_slate"/>
    </visual>
    <collision>
      <origin xyz="0 0 0.0285" rpy="0 0 0"/>
      <geometry>
        <cylinder radius="0.056" length="0.057"/>
      </geometry>
    </collision>
  </link>

  <joint name="sensor_joint" type="fixed">
    <parent link="robot_base"/>
    <child link="laser_sensor"/>
    <origin xyz="0.0 0.0 0.08" rpy="0 0 0"/>
  </joint>

  <!-- Front-Deck IMU Module (PCB + QFN IC + pin header at x = +0.115, top deck z = +0.08) -->
  <link name="imu_link">
    <visual>
      <origin xyz="0 0 0.0035" rpy="0 0 0"/>
      <geometry>
        <box size="0.046 0.038 0.007"/>
      </geometry>
      <material name="imu_green"/>
    </visual>
    <visual>
      <origin xyz="0.003 0 0.0095" rpy="0 0 0"/>
      <geometry>
        <box size="0.016 0.016 0.005"/>
      </geometry>
      <material name="wheel_black"/>
    </visual>
    <visual>
      <origin xyz="-0.016 0 0.009" rpy="0 0 0"/>
      <geometry>
        <box size="0.005 0.028 0.004"/>
      </geometry>
      <material name="hub_silver"/>
    </visual>
    <collision>
      <origin xyz="0 0 0.006" rpy="0 0 0"/>
      <geometry>
        <box size="0.046 0.038 0.012"/>
      </geometry>
    </collision>
  </link>

  <joint name="imu_joint" type="fixed">
    <parent link="robot_base"/>
    <child link="imu_link"/>
    <origin xyz="0.115 0.0 0.08" rpy="0 0 0"/>
  </joint>

  <!-- Front Stereo RGB-D Camera Bar (upper-front brow at x = +0.222, z = +0.062 above axle = 0.142 above floor) -->
  <link name="camera_link">
    <visual>
      <origin xyz="0 0 0" rpy="0 0 0"/>
      <geometry>
        <box size="0.032 0.108 0.028"/>
      </geometry>
      <material name="camera_grey"/>
    </visual>
    <!-- Dark front optical visor faceplate -->
    <visual>
      <origin xyz="0.016 0 0" rpy="0 0 0"/>
      <geometry>
        <box size="0.004 0.096 0.018"/>
      </geometry>
      <material name="deck_slate"/>
    </visual>
    <!-- Left, Center, Right optical lenses (+X forward) -->
    <visual>
      <origin xyz="0.018 0.030 0" rpy="0 1.57079632679 0"/>
      <geometry>
        <cylinder radius="0.006" length="0.005"/>
      </geometry>
      <material name="wheel_black"/>
    </visual>
    <visual>
      <origin xyz="0.018 0.0 0" rpy="0 1.57079632679 0"/>
      <geometry>
        <cylinder radius="0.006" length="0.005"/>
      </geometry>
      <material name="wheel_black"/>
    </visual>
    <visual>
      <origin xyz="0.018 -0.030 0" rpy="0 1.57079632679 0"/>
      <geometry>
        <cylinder radius="0.006" length="0.005"/>
      </geometry>
      <material name="wheel_black"/>
    </visual>
    <!-- Front camera status LED -->
    <visual>
      <origin xyz="0.0185 0.042 0.005" rpy="0 0 0"/>
      <geometry>
        <box size="0.002 0.006 0.003"/>
      </geometry>
      <material name="accent_cyan"/>
    </visual>
    <collision>
      <origin xyz="0 0 0" rpy="0 0 0"/>
      <geometry>
        <box size="0.036 0.108 0.028"/>
      </geometry>
    </collision>
  </link>

  <joint name="camera_joint" type="fixed">
    <parent link="robot_base"/>
    <child link="camera_link"/>
    <origin xyz="0.222 0.0 0.062" rpy="0 0 0"/>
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
"""
Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
"""

from launch import LaunchDescription
from launch_ros.actions import Node


def generate_launch_description():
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
Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/

Starts:
1. robot_state_publisher (broadcasts TF transforms from URDF)
2. joint_state_publisher (publishes default wheel joint angles)
3. static_transform_publisher (connects world to base_footprint)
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
    # Retrieve package share directory
    pkg_share = get_package_share_directory('ros2_learning_tf2')

    # Path to URDF and RViz configuration
    urdf_path = os.path.join(pkg_share, 'urdf', 'simplebot.urdf')
    rviz_config_path = os.path.join(pkg_share, 'rviz', 'simple.rviz')
    if not os.path.exists(rviz_config_path):
        rviz_config_path = os.path.join(pkg_share, 'rviz', 'simplebot.rviz')

    with open(urdf_path, 'r') as urdf_file:
        robot_description = urdf_file.read()

    # Launch configuration variables
    use_rviz = LaunchConfiguration('use_rviz')

    # Declare launch arguments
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
        output='screen',
        parameters=[{'robot_description': robot_description}]
    )

    # 3. Static Transform Publisher: connects world -> base_footprint
    static_world_to_base_node = Node(
        package='tf2_ros',
        executable='static_transform_publisher',
        name='static_world_broadcaster',
        arguments=['--x', '0', '--y', '0', '--z', '0',
                   '--yaw', '0', '--pitch', '0', '--roll', '0',
                   '--frame-id', 'world', '--child-frame-id', 'base_footprint'],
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
    Property Tree Widget:
      Expanded:
        - /Global Options1
        - /Status1
        - /RobotModel1
        - /TF1
      Splitter Ratio: 0.5
    Tree Height: 557
Visualization Manager:
  Class: ""
  Displays:
    - Alpha: 0.5
      Cell Size: 1
      Class: rviz_default_plugins/Grid
      Color: 160; 160; 164
      Enabled: true
      Line Style:
        Line Width: 0.03
        Value: Lines
      Name: Grid
      Normal Cell Count: 0
      Offset:
        X: 0
        Y: 0
        Z: 0
      Plane: XY
      Plane Cell Count: 10
      Reference Frame: <Fixed Frame>
      Value: true
    - Alpha: 1
      Class: rviz_default_plugins/RobotModel
      Collision Enabled: false
      Description File: ""
      Description Source: Topic
      Description Topic:
        Depth: 5
        Durability Policy: Transient Local
        History Policy: Keep Last
        Reliability Policy: Reliable
        Value: /robot_description
      Enabled: true
      Name: RobotModel
      TF Prefix: ""
      Update Interval: 0
      Value: true
      Visual Enabled: true
    - Class: rviz_default_plugins/TF
      Enabled: true
      Frame Timeout: 15
      Frames:
        All Enabled: true
      Marker Scale: 0.5
      Name: TF
      Show Arrows: true
      Show Axes: true
      Show Names: true
      Tree:
        {}
      Update Interval: 0
      Value: true
  Enabled: true
  Global Options:
    Background Color: 48; 48; 48
    Fixed Frame: world
    Frame Rate: 30
  Name: root
  Tools:
    - Class: rviz_default_plugins/Interact
      Hide Inactive Objects: true
    - Class: rviz_default_plugins/MoveCamera
    - Class: rviz_default_plugins/Select
  Transformation:
    Current:
      Class: rviz_default_plugins/TF
  Value: true
  Views:
    Current:
      Class: rviz_default_plugins/Orbit
      Distance: 3.0
      Focal Point:
        X: 0
        Y: 0
        Z: 0.2
      Focal Shape Size: 0.05
      Invert Z Axis: false
      Name: Current View
      Near Clip Distance: 0.01
      Pitch: 0.5
      Target Frame: <Fixed Frame>
      Value: Orbit (rviz_default_plugins)
      Yaw: 0.8
Window Geometry:
  Height: 800
  Width: 1000
  X: 100
  Y: 100
```

---

### Step 3.11: C++ Header Files (`include/ros2_learning_tf2/*.hpp`)

For modular C++ development, header files declare the node classes and members:

#### 1. `include/ros2_learning_tf2/static_frame_broadcaster.hpp`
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
<!--
  Author: Rahul Ramasamy
  Email: rahul.r.joshua123@gmail.com
  GitHub: https://github.com/rahul-r-joshua
  Portfolio: https://rahul-r-joshua.github.io/portfolio/
-->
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
  <exec_depend>joint_state_publisher</exec_depend>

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
# Author: Rahul Ramasamy
# Email: rahul.r.joshua123@gmail.com
# GitHub: https://github.com/rahul-r-joshua
# Portfolio: https://rahul-r-joshua.github.io/portfolio/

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

> [!IMPORTANT]
> **Multi-Terminal Broadcaster & Listener Architecture**
>
> In TF2, `sensor_coordinate_listener` (Terminal 3) and `tf2_echo` (Terminal 4) are **listeners** (consumers); they do **not** generate transforms.
> For the listener to resolve frames, the broadcasters must be actively running in parallel:
>
> - **Terminal 1** (`static_frame_broadcaster`): Publishes the static `robot_base` $\to$ `laser_sensor` transform.
> - **Terminal 2** (`dynamic_frame_broadcaster`): Publishes the dynamic `world` $\to$ `robot_base` transform.
> Keep Terminals 1 and 2 open and running simultaneously before executing the commands in Terminals 3 and 4!

### Scenario A: Running Broadcasters & Listener (Python or C++)
You can choose pure Python or pure C++ pipelines, or mix and match transparently:

#### Terminal 1 — Option A: Static Broadcaster (Python)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_tf2 static_frame_broadcaster
```
*What this runs:* Starts the Python node that announces the fixed mounting offset of the LiDAR sensor (`x=0.2 m`, `z=0.15 m`) bolted onto `robot_base`. Leave it running so other nodes can read `/tf_static`.

*Expected Output:* Confirms the static transform was published once on `/tf_static`:
```text
[INFO] [...] [static_frame_broadcaster]: Published STATIC transform: 'robot_base' -> 'laser_sensor' [x=0.2, y=0.0, z=0.15]
```

#### Terminal 1 — Option B: Static Broadcaster (C++)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_tf2 static_frame_broadcaster_cpp
```
*What this runs:* Starts the C++ version of the same static broadcaster node (run either Option A or Option B, not both). Leave it running while testing listeners.

*Expected Output:* Confirms the C++ node published the static sensor offset on `/tf_static`:
```text
[INFO] [...] [static_frame_broadcaster]: Published STATIC transform (C++): 'robot_base' -> 'laser_sensor' [x=0.20, y=0.00, z=0.15]
```

#### Terminal 2 — Option A: Dynamic Broadcaster (Python)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_tf2 dynamic_frame_broadcaster
```
*What this runs:* Starts the Python node that pretends the robot is driving and turning in `world` space, publishing updated `world` $\to$ `robot_base` positions 10 times per second (`10 Hz`) on `/tf`.

*Expected Output:* Prints a startup message and keeps running silently while broadcasting at 10 Hz:
```text
[INFO] [...] [dynamic_frame_broadcaster]: Dynamic TF broadcaster active: broadcasting 'world' -> 'robot_base' @ 10 Hz
```

#### Terminal 2 — Option B: Dynamic Broadcaster (C++)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_tf2 dynamic_frame_broadcaster_cpp
```
*What this runs:* Starts the C++ version of the moving-robot broadcaster (run either Option A or Option B, not both). Leave it running alongside Terminal 1.

*Expected Output:* Prints the C++ startup confirmation and broadcasts `world` $\to$ `robot_base` at 10 Hz:
```text
[INFO] [...] [dynamic_frame_broadcaster]: Dynamic TF broadcaster active (C++): broadcasting 'world' -> 'robot_base' @ 10 Hz
```

#### Terminal 3 — Option A: Sensor Coordinate Listener (Python)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_tf2 sensor_coordinate_listener
```
*What this runs:* Starts the Python listener node, which reads both `/tf_static` and `/tf` once per second to translate a pretend obstacle `1.50 m` in front of the LiDAR into `robot_base` (`1.70 m`) and `world` coordinates.

*Expected Output:* Logs readiness and then prints the resolved obstacle and sensor positions every second (the `world` coordinates grow as the robot drives):
```text
[INFO] [...] [sensor_coordinate_listener]: SensorCoordinateListener ready. Listening for 'world' <-> 'laser_sensor' transforms...
[INFO] [...] [sensor_coordinate_listener]: [COORDINATE RESOLUTION]
  * Detected Obstacle in 'laser_sensor' frame : (x=1.50 m, y=0.00 m)
  * Obstacle in 'robot_base' frame            : (x=1.70 m)
  * Laser Sensor origin in 'world' frame     : (x=0.38 m, y=0.23 m)
  -------------------------------------------------------
```

#### Terminal 3 — Option B: Sensor Coordinate Listener (C++)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_tf2 sensor_coordinate_listener_cpp
```
*What this runs:* Starts the C++ listener node to do the same coordinate math (run either Option A or Option B). It shows that Python and C++ TF2 nodes work together seamlessly.

*Expected Output:* Logs C++ readiness and prints the updated obstacle and LiDAR `world` coordinates once per second:
```text
[INFO] [...] [sensor_coordinate_listener]: SensorCoordinateListener ready (C++). Listening for 'world' <-> 'laser_sensor' transforms...
[INFO] [...] [sensor_coordinate_listener]: [COORDINATE RESOLUTION]
  * Detected Obstacle in 'laser_sensor' frame : (x=1.50 m, y=0.00 m)
  * Obstacle in 'robot_base' frame            : (x=1.70 m)
  * Laser Sensor origin in 'world' frame     : (x=0.40 m, y=0.26 m)
  -------------------------------------------------------
```

---

### Scenario B: Inspecting the TF Tree with Official CLI Tools
In **Terminal 4**:

#### Echo Real-Time Transform (robot_base -> laser_sensor)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run tf2_ros tf2_echo robot_base laser_sensor
```
*What this checks:* Queries TF2 directly from the terminal to verify the fixed mounting offset between the robot's chassis (`robot_base`) and the LiDAR (`laser_sensor`). Press `Ctrl+C` to stop.

*Expected Output:* Shows the constant translation `[0.200, 0.000, 0.150]` and zero rotation:
```text
At time 0.0
- Translation: [0.200, 0.000, 0.150]
- Rotation: in Quaternion (xyzw) [0.000, 0.000, 0.000, 1.000]
- Rotation: in RPY (radian) [0.000, -0.000, 0.000]
- Rotation: in RPY (degree) [0.000, -0.000, 0.000]
- Matrix:
  1.000  0.000  0.000  0.200
  0.000  1.000  0.000  0.000
  0.000  0.000  1.000  0.150
  0.000  0.000  0.000  1.000
```

#### Echo Global Transform (world -> laser_sensor)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run tf2_ros tf2_echo world laser_sensor
```
*What this checks:* Asks TF2 to chain two transforms together (`world` $\to$ `robot_base` $\to$ `laser_sensor`) so you can see where the LiDAR is in the global room over time. Press `Ctrl+C` to stop.

*Expected Output:* Streams changing live position and rotation values (exact numbers depend on how long the dynamic broadcaster has been running):
```text
At time ...
- Translation: [0.720, 0.492, 0.150]
- Rotation: in Quaternion (xyzw) [0.000, 0.000, 0.026, 1.000]
- Rotation: in RPY (radian) [0.000, -0.000, 0.052]
- Rotation: in RPY (degree) [0.000, -0.000, 2.954]
- Matrix:
  0.999 -0.052  0.000  0.720
  0.052  0.999  0.000  0.492
  0.000  0.000  1.000  0.150
  0.000  0.000  0.000  1.000
```

#### Monitor Frame Broadcast Frequencies
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run tf2_ros tf2_monitor
```
*What this checks:* Listens to all TF frames for 10 seconds and reports how fast (`Hz`) and how quickly (delay) each frame is being published. Press `Ctrl+C` when finished.

*Expected Output:* Prints a 10-second summary showing `laser_sensor` and `robot_base` update rates (~10 Hz for `robot_base`):
```text
Gathering data on all frames for 10 seconds...

RESULTS: for all Frames

Frames:
Frame: laser_sensor, published by <no authority available>, Average Delay: ..., Max Delay: ...
Frame: robot_base, published by <no authority available>, Average Delay: 0.000303271, Max Delay: 0.000484705

All Broadcasters:
Node: <no authority available> 10.1159 Hz, Average Delay: 0.0166698 Max Delay: ...
```

#### Generate PDF Diagram of TF Tree
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run tf2_tools view_frames -o frames
```
*What this runs:* Records 5 seconds of live `/tf` and `/tf_static` traffic and draws the complete coordinate family tree into `frames.pdf` (and `frames.gv`) in your current folder.

*Expected Output:* Reports the 5-second capture, PDF creation, and the YAML tree showing `robot_base` under `world` and `laser_sensor` under `robot_base`:
```text
[INFO] [...] [view_frames]: Listening to tf data for 5.0 seconds...
[INFO] [...] [view_frames]: Generating graph in frames.pdf file...
[INFO] [...] [view_frames]: Result:tf2_msgs.srv.FrameGraph_Response(frame_yaml="laser_sensor: \n  parent: 'robot_base'\n  broadcaster: 'default_authority'\n  rate: 10000.000\n  ...\nrobot_base: \n  parent: 'world'\n  broadcaster: 'default_authority'\n  rate: 10.250\n  ...\n")
```

#### Launch Complete TF2 Demo Pipeline (`tf2_demo.launch.py`)

> [!CAUTION]
> **Stop Manual Scenario A Terminals (1–3) Before Launching**
>
> Press **`Ctrl+C`** to close the manually launched nodes from Scenario A (`static_frame_broadcaster`, `dynamic_frame_broadcaster`, `sensor_coordinate_listener`) before running `tf2_demo.launch.py`, or you will have duplicate broadcasters publishing conflicting `world -> robot_base` and `robot_base -> laser_sensor` transforms!

```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 launch ros2_learning_tf2 tf2_demo.launch.py
```
*What this runs:* Starts all three Scenario A nodes (`static_broadcaster`, `dynamic_broadcaster`, and `coord_listener`) together in one terminal using a single launch file. Leave it running while trying the inspection commands below.

*Expected Output:* Shows all 3 processes starting and prints the resolved obstacle coordinates every second:
```text
[INFO] [launch.user]: ...
[INFO] [static_frame_broadcaster-1]: process started with pid [...]
[INFO] [dynamic_frame_broadcaster-2]: process started with pid [...]
[INFO] [sensor_coordinate_listener-3]: process started with pid [...]
[sensor_coordinate_listener-3] [INFO] [...] [coord_listener]: SensorCoordinateListener ready. Listening for 'world' <-> 'laser_sensor' transforms...
[dynamic_frame_broadcaster-2] [INFO] [...] [dynamic_broadcaster]: Dynamic TF broadcaster active: broadcasting 'world' -> 'robot_base' @ 10 Hz
[static_frame_broadcaster-1] [INFO] [...] [static_broadcaster]: Published STATIC transform: 'robot_base' -> 'laser_sensor' [x=0.2, y=0.0, z=0.15]
[sensor_coordinate_listener-3] [INFO] [...] [coord_listener]: [COORDINATE RESOLUTION]
[sensor_coordinate_listener-3]   * Detected Obstacle in 'laser_sensor' frame : (x=1.50 m, y=0.00 m)
[sensor_coordinate_listener-3]   * Obstacle in 'robot_base' frame            : (x=1.70 m)
[sensor_coordinate_listener-3]   * Laser Sensor origin in 'world' frame     : (x=0.38 m, y=0.23 m)
```

#### View Generated Frame Diagram

##### Option A: Open PDF in GUI Document Viewer
```bash
evince frames.pdf &
```

##### Option B: Inspect World to Robot Base Transform via CLI (Headless / Docker)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run tf2_ros tf2_echo world robot_base
```
*What this checks:* Inspects the live moving position and yaw angle of the robot chassis (`robot_base`) relative to the `world` origin. Press `Ctrl+C` to stop.

*Expected Output:* Prints updating 3D translation, quaternion, RPY angles, and 4x4 matrix values (exact numbers change over time):
```text
At time ...
- Translation: [0.940, 0.356, 0.000]
- Rotation: in Quaternion (xyzw) [0.000, 0.000, -0.050, 0.999]
- Rotation: in RPY (radian) [0.000, 0.000, -0.100]
- Rotation: in RPY (degree) [0.000, 0.000, -5.729]
- Matrix:
  0.995  0.100  0.000  0.940
 -0.100  0.995 -0.000  0.356
 -0.000  0.000  1.000  0.000
  0.000  0.000  0.000  1.000
```

##### Option C: Inspect Robot Base to Laser Sensor Transform via CLI (Headless / Docker)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run tf2_ros tf2_echo robot_base laser_sensor
```
*What this checks:* Inspects the fixed LiDAR mounting offset from `robot_base` to `laser_sensor` while `tf2_demo.launch.py` is running. Press `Ctrl+C` to stop.

*Expected Output:* Prints the constant static transform (`x=0.200 m`, `z=0.150 m`, zero rotation):
```text
At time 0.0
- Translation: [0.200, 0.000, 0.150]
- Rotation: in Quaternion (xyzw) [0.000, 0.000, 0.000, 1.000]
- Rotation: in RPY (radian) [0.000, -0.000, 0.000]
- Rotation: in RPY (degree) [0.000, -0.000, 0.000]
```

---

### Scenario C: Visualizing & Verifying SimpleBot (URDF + RViz2)

> [!CAUTION]
> **Stop `tf2_demo.launch.py` Before Launching SimpleBot**
>
> Stop any broadcasters left running from Scenario A or `tf2_demo.launch.py` (`Ctrl+C`) first — `view_simplebot.launch.py` broadcasts `world -> base_footprint` alongside the URDF `robot_state_publisher` (`base_footprint -> robot_base`).

#### Terminal 1 — Option A: Launch SimpleBot with 3D RViz2 GUI
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 launch ros2_learning_tf2 view_simplebot.launch.py use_rviz:=true
```
*What this runs:* Starts the 3D robot visualizer window (`rviz2`) together with 3 background helper nodes (`static_world_broadcaster`, `robot_state_publisher`, and `joint_state_publisher`).

*Expected Output:* Launches the RViz2 3D SimpleBot window and prints the same node startup logs as Option B (`got segment ...` for every link plus `rviz2-4` starting).

#### Terminal 1 — Option B: Launch SimpleBot Headless (No GUI)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 launch ros2_learning_tf2 view_simplebot.launch.py use_rviz:=false
```
*What this runs:* Starts the exact same 3 robot nodes without opening the RViz2 window (useful over SSH, inside Docker containers, or when testing in terminals). **Leave this terminal running** while running the verification commands below in Terminal 2.

*Expected Output (Terminal 1):*
```text
[static_transform_publisher-3] [INFO] ... [static_world_broadcaster]: Spinning until stopped - publishing transform
[static_transform_publisher-3] from 'world' to 'base_footprint'
[robot_state_publisher-1] [INFO] ... [robot_state_publisher]: got segment base_footprint
[robot_state_publisher-1] [INFO] ... [robot_state_publisher]: got segment camera_link
[robot_state_publisher-1] [INFO] ... [robot_state_publisher]: got segment front_caster_wheel
[robot_state_publisher-1] [INFO] ... [robot_state_publisher]: got segment imu_link
[robot_state_publisher-1] [INFO] ... [robot_state_publisher]: got segment laser_sensor
[robot_state_publisher-1] [INFO] ... [robot_state_publisher]: got segment left_wheel
[robot_state_publisher-1] [INFO] ... [robot_state_publisher]: got segment rear_caster_wheel
[robot_state_publisher-1] [INFO] ... [robot_state_publisher]: got segment right_wheel
[robot_state_publisher-1] [INFO] ... [robot_state_publisher]: got segment robot_base
[joint_state_publisher-2] [INFO] ... [joint_state_publisher]: Waiting for robot_description to be published on the robot_description topic...
```

> [!NOTE]
> **Is `[joint_state_publisher]: Waiting for robot_description...` an error?**
>
> **No! That message is normal startup behavior.** Think of `robot_state_publisher` as the teacher announcing the robot blueprint on the `/robot_description` topic, and `joint_state_publisher` prints `"Waiting for..."` once as it tunes in to listen. As soon as `got segment ...` appears, it receives the blueprint automatically and begins publishing the wheel joint angles. You can prove it is working with the Terminal 2 checks below!

#### Terminal 2 — Step 1: Check That All 3 Robot Nodes Are Running
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 node list
```
*What this checks:* Lists every active ROS 2 program. Confirm all 3 SimpleBot nodes are alive before inspecting topics or transforms.

*Expected Output:*
```text
/joint_state_publisher
/robot_state_publisher
/static_world_broadcaster
```

#### Terminal 2 — Step 2: Confirm Wheel Joint Angles Are Publishing (`/joint_states`)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 topic echo /joint_states --once
```
*What this checks:* Grabs one single snapshot (`--once`) from the `/joint_states` topic. Seeing both `left_wheel_joint` and `right_wheel_joint` proves `joint_state_publisher` successfully received `/robot_description` and is actively broadcasting the wheel positions so `robot_state_publisher` can place the wheels in 3D.

*Expected Output:*
```text
header:
  stamp:
    sec: ...
    nanosec: ...
  frame_id: ''
name:
- left_wheel_joint
- right_wheel_joint
position:
- 0.0
- 0.0
velocity: []
effort: []
---
```

#### Terminal 2 — Step 3: Verify the LiDAR Sensor Transform (`world -> laser_sensor`)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run tf2_ros tf2_echo world laser_sensor
```
*What this checks:* Measures the final 3D coordinates of the centered LiDAR turret relative to `world` (`0.08 m` chassis offset + `0.08 m` deck height = `0.16 m` above the floor). Press `Ctrl+C` to stop `tf2_echo`.

*Expected Output:*
```text
- Translation: [0.000, 0.000, 0.160]
- Rotation: in RPY (radian) [0.000, -0.000, 0.000]
```

#### Terminal 2 — Step 4: Verify the Left Wheel Transform (`world -> left_wheel`)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run tf2_ros tf2_echo world left_wheel
```
*What this checks:* Confirms that combining `/joint_states` (`left_wheel_joint = 0.0`) with the URDF tree connects the rotating left wheel to `world` at axle height (`z = 0.080 m`, `y = +0.166 m`). Press `Ctrl+C` to stop `tf2_echo`.

*Expected Output:*
```text
- Translation: [0.000, 0.166, 0.080]
- Rotation: in RPY (radian) [0.000, -0.000, 0.000]
```

---

## ❓ Stage 7: Questions & Challenge Exercises

### Conceptual Review Questions
1. **Why does TF2 separate `/tf` and `/tf_static` topics?**
   <details>
   <summary>Click to view answer</summary>

   Dynamic transforms change continuously at high rates (e.g. 10–100 Hz), requiring `transient_local` or volatile streaming. Static transforms never change; publishing them once with latching QoS on `/tf_static` saves substantial DDS network bandwidth.
   </details>

2. **What happens if a node queries `lookup_transform` for a timestamp that hasn't arrived yet?**
   <details>
   <summary>Click to view answer</summary>

   It throws an extrapolation or lookup exception (`tf2::ExtrapolationException` / `TransformException`). Using `tf2::TimePointZero` requests the latest available transform in the buffer.
   </details>

3. **What coordinate convention does ROS 2 use?**
   <details>
   <summary>Click to view answer</summary>

   REP 103 standard: X-forward (red), Y-left (green), Z-up (blue).
   </details>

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

## 💡 Stage 8: Challenge Solution

> 💡 **Solutions & Run Commands:** See [solutions/README.md](solutions/README.md) for complete Python & C++ `CameraFrameBroadcaster` code, build instructions, and `tf2_echo` verification commands.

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
