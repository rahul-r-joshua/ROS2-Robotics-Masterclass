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
