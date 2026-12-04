#!/usr/bin/env python3
"""
Solution to Lesson 07 Challenge:
Camera Frame Broadcaster.
Adds 'camera_link' as a child frame of 'robot_base' positioned at:
x=0.10m, y=0.0m, z=0.45m with a slight downward pitch.

Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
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

        # Rotation around Y axis (pitch) converted to quaternion:
        # qx = 0, qy = sin(pitch/2), qz = 0, qw = cos(pitch/2)
        t.transform.rotation.x = 0.0
        t.transform.rotation.y = math.sin(pitch / 2.0)
        t.transform.rotation.z = 0.0
        t.transform.rotation.w = math.cos(pitch / 2.0)

        self._broadcaster.sendTransform(t)
        self.get_logger().info(
            f"Published STATIC camera transform: '{t.header.frame_id}' -> '{t.child_frame_id}' "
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
