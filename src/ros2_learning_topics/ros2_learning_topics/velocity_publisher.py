#!/usr/bin/env python3
"""
Lesson 02: Virtual Robot Velocity Publisher
Publishes geometry_msgs/msg/Twist commands to control simulated robot velocity.

Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
"""

import math
import rclpy
from rclpy.executors import ExternalShutdownException
from rclpy.node import Node
from geometry_msgs.msg import Twist


class VelocityPublisher(Node):
    def __init__(self, topic: str = '/robot/cmd_vel', rate_hz: float = 5.0):
        super().__init__('velocity_publisher')
        self.topic = topic
        self.publisher_ = self.create_publisher(Twist, self.topic, 10)
        self.step = 0

        self.timer = self.create_timer(1.0 / rate_hz, self._timer_callback)
        self.get_logger().info(f"VelocityPublisher active on '{self.topic}' at {rate_hz} Hz.")

    def _timer_callback(self):
        cmd = Twist()
        self.step += 1

        # Simulate a smoothly oscillating linear and angular velocity
        cmd.linear.x = 0.5 + 0.2 * math.sin(self.step * 0.1)
        cmd.linear.y = 0.0
        cmd.linear.z = 0.0

        cmd.angular.x = 0.0
        cmd.angular.y = 0.0
        cmd.angular.z = 0.3 * math.cos(self.step * 0.1)

        self.publisher_.publish(cmd)
        self.get_logger().info(
            f"Sent {self.topic} -> Linear X: {cmd.linear.x:.2f} m/s, Angular Z: {cmd.angular.z:.2f} rad/s"
        )


def main(args=None):
    rclpy.init(args=args)
    node = VelocityPublisher()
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
