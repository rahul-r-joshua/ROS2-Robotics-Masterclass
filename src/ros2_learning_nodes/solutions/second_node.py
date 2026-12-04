#!/usr/bin/env python3
"""
Solution to Lesson 01 Challenge:
Creating an independent second node with a unique name, custom logging, and faster timer.

Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
"""

import rclpy
from rclpy.executors import ExternalShutdownException
from rclpy.node import Node


class SensorMonitorNode(Node):
    def __init__(self):
        # 1. Provide a unique node name to avoid graph collisions
        super().__init__('sensor_monitor_node')

        self.reading_count = 0
        # 2. Faster timer period: 0.5 seconds (2.0 Hz)
        self.period = 0.5

        self.get_logger().info(f"Initialized {self.get_name()} with update rate {1.0/self.period} Hz")
        self.timer = self.create_timer(self.period, self._monitor_callback)

    def _monitor_callback(self):
        self.reading_count += 1
        self.get_logger().info(f"[{self.get_name()}] Sensor check cycle #{self.reading_count} - Status: HEALTHY")


def main(args=None):
    rclpy.init(args=args)
    node = SensorMonitorNode()
    try:
        rclpy.spin(node)
    except (KeyboardInterrupt, ExternalShutdownException):
        node.get_logger().info("Shutting down sensor monitor...")
    finally:
        node.destroy_node()
        if rclpy.ok():
            rclpy.shutdown()


if __name__ == '__main__':
    main()
