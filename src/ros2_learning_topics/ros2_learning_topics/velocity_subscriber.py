#!/usr/bin/env python3
"""
Lesson 02: Virtual Robot Velocity Subscriber
Subscribes to '/robot/cmd_vel' and computes telemetry statistics.

Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
"""

import rclpy
from rclpy.executors import ExternalShutdownException
from rclpy.node import Node
from geometry_msgs.msg import Twist


class VelocitySubscriber(Node):
    def __init__(self, topic: str = '/robot/cmd_vel'):
        super().__init__('velocity_subscriber')
        self.topic = topic
        self.received_samples = 0
        self.last_linear_speed = 0.0
        self.last_angular_speed = 0.0

        self.subscription = self.create_subscription(
            Twist,
            self.topic,
            self._velocity_callback,
            10
        )
        self.get_logger().info(f"VelocitySubscriber waiting for commands on '{self.topic}'...")

    def _velocity_callback(self, msg: Twist):
        self.received_samples += 1
        self.last_linear_speed = msg.linear.x
        self.last_angular_speed = msg.angular.z

        # Display formatted speed telemetry
        self.get_logger().info(
            f"[ROBOT SPEED] Linear: {msg.linear.x:.2f} m/s | Angular: {msg.angular.z:.2f} rad/s "
            f"(Sample #{self.received_samples})"
        )


def main(args=None):
    rclpy.init(args=args)
    node = VelocitySubscriber()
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
