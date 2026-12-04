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
