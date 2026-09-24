# Lesson 07 Solution: Static Camera Frame Broadcaster (Python & C++)

**Author:** Rahul Ramasamy  
- **GitHub:** [https://github.com/rahul-r-joshua](https://github.com/rahul-r-joshua)  
- **Portfolio:** [https://rahul-r-joshua.github.io/portfolio/](https://rahul-r-joshua.github.io/portfolio/)  
- **LinkedIn:** [https://www.linkedin.com/in/rahul-ramasamy-in/](https://www.linkedin.com/in/rahul-ramasamy-in/)  
- **Email:** rahul.r.joshua123@gmail.com  

---

## 🎯 Solution Overview

The Lesson 07 Challenge extends the SimpleBot kinematic tree by attaching an optical camera sensor (`camera_link`) rigidly to the robot chassis (`robot_base`):
- Translation: `x = 0.10 m`, `y = 0.00 m`, `z = 0.45 m`
- Rotation: pitch downward by 0.2 radians (~11.46 degrees) around the Y-axis.
- Orientation quaternion: $q = [x=0.0, y=\sin(\theta/2), z=0.0, w=\cos(\theta/2)]$.

---

## 📂 Source Code Implementation

### 1. Python Solution (`solutions/camera_frame_broadcaster.py`)
```python
#!/usr/bin/env python3
"""
Solution to Lesson 07 Challenge:
Camera Frame Broadcaster (Python).

Author: Rahul Ramasamy
"""

import math
import rclpy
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
    except KeyboardInterrupt:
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
```cpp
/**
 * @file camera_frame_broadcaster.cpp
 * @brief Solution to Lesson 07 Challenge in C++: Camera Frame Broadcaster
 * @author Rahul Ramasamy
 */

#include <cmath>
#include <memory>
#include "rclcpp/rclcpp.hpp"
#include "geometry_msgs/msg/transform_stamped.hpp"
#include "tf2_ros/static_transform_broadcaster.h"

class CameraFrameBroadcaster : public rclcpp::Node
{
public:
  CameraFrameBroadcaster()
  : Node("camera_frame_broadcaster")
  {
    broadcaster_ = std::make_shared<tf2_ros::StaticTransformBroadcaster>(this);

    double pitch = 0.2;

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

private:
  std::shared_ptr<tf2_ros::StaticTransformBroadcaster> broadcaster_;
};

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<CameraFrameBroadcaster>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
```

---

## 🚀 Execution & Verification

### Terminal 1 — Option A: Run Camera Frame Broadcaster (Python)
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_tf2 camera_frame_broadcaster
```

### Terminal 1 — Option B: Run Camera Frame Broadcaster (C++)
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_tf2 camera_frame_broadcaster_cpp
```

### Terminal 2: Verify Camera Frame Transform
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run tf2_ros tf2_echo robot_base camera_link
```

---

⬅️ **Back to:** [Lesson 07: SimpleBot URDF & TF2 Transforms](../README.md)
