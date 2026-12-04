#!/usr/bin/env python3
"""
Lesson 01: Hello Node
Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
Demonstrates fundamental rclpy node creation, periodic timers (heartbeats),
and clean context shutdown.
"""

import rclpy
from rclpy.executors import ExternalShutdownException
from rclpy.node import Node


class HelloNode(Node):
    """A minimal, robust beginner node that logs a greeting and periodic heartbeat."""

    def __init__(self, node_name: str = 'hello_node', timer_period: float = 1.0):
        super().__init__(node_name)
        self.counter = 0
        self.timer_period = timer_period

        # Display personalized beginner-friendly greeting
        self.get_logger().info("Hello Rahul! Welcome to ROS 2 Robotics Learning Lab.")
        self.get_logger().info(f"Heartbeat interval set to {self.timer_period} second(s).")

        # Periodic timer (heartbeat)
        self.timer = self.create_timer(self.timer_period, self._timer_callback)

    def _timer_callback(self):
        """Periodic callback invoked by the ROS 2 executor."""
        self.counter += 1
        self.get_logger().info(
            f"Heartbeat #{self.counter} - ROS 2 is running smoothly."
        )


def main(args=None):
    # Initialize the ROS 2 Python client library
    rclpy.init(args=args)

    node = HelloNode()

    try:
        # Keep the node running and processing callbacks until interrupted
        rclpy.spin(node)
    except (KeyboardInterrupt, ExternalShutdownException):
        # Normal, expected user termination via Ctrl+C or SIGINT/SIGTERM
        pass
    finally:
        # Clean destruction order:
        # 1. Destroy node first to release timers and executors
        node.destroy_node()
        # 2. Check if rclpy is active before shutting down context to avoid duplicate calls
        if rclpy.ok():
            rclpy.shutdown()


if __name__ == '__main__':
    main()
