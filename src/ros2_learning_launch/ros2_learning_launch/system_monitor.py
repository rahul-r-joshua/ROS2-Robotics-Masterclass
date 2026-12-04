#!/usr/bin/env python3
"""
Lesson 06: System Monitor Node
Monitors 'sensor/filtered_data' and raises alerts if objects approach within 1.5 meters.

Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
"""

import rclpy
from rclpy.executors import ExternalShutdownException
from rclpy.node import Node
from std_msgs.msg import Float32


class SystemMonitor(Node):
    def __init__(self):
        super().__init__('system_monitor')
        self.sub = self.create_subscription(Float32, 'sensor/filtered_data', self._monitor_callback, 10)
        self.get_logger().info("SystemMonitor listening to 'sensor/filtered_data' for safety diagnostics...")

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
        try:
            node.destroy_node()
        except Exception:
            pass
        if rclpy.ok():
            rclpy.shutdown()


if __name__ == '__main__':
    main()
