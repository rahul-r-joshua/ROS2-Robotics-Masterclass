#!/usr/bin/env python3
"""
Lesson 01: Companion Node
Demonstrates running multiple independent nodes in parallel with unique names.

Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
"""

import rclpy
from rclpy.executors import ExternalShutdownException
from rclpy.node import Node


class CompanionNode(Node):
    def __init__(self):
        super().__init__('companion_node')
        self.count = 0
        self.get_logger().info(f"Hello from companion node '{self.get_name()}'!")
        self.timer = self.create_timer(2.0, self._tick)

    def _tick(self):
        self.count += 1
        self.get_logger().info(f"[{self.get_name()}] Companion tick #{self.count}")


def main(args=None):
    rclpy.init(args=args)
    node = CompanionNode()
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
