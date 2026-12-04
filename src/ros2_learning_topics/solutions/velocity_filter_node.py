#!/usr/bin/env python3
"""
Solution to Lesson 02 Challenge:
Velocity Safety Filter Node.
Subscribes to '/robot/cmd_vel', limits linear and angular speed,
and republishes safe commands to '/robot/safe_cmd_vel'.

Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
"""

import rclpy
from rclpy.executors import ExternalShutdownException
from rclpy.node import Node
from geometry_msgs.msg import Twist


class VelocityFilterNode(Node):
    def __init__(self, max_linear_speed: float = 0.55, max_angular_speed: float = 0.25):
        super().__init__('velocity_filter_node')
        self.max_linear_speed = max_linear_speed
        self.max_angular_speed = max_angular_speed

        # Input subscriber
        self.sub = self.create_subscription(
            Twist,
            '/robot/cmd_vel',
            self._filter_callback,
            10
        )

        # Output publisher for filtered safe velocity
        self.pub = self.create_publisher(
            Twist,
            '/robot/safe_cmd_vel',
            10
        )

        self.get_logger().info(
            f"VelocityFilterNode active: Clamping linear <= {self.max_linear_speed} m/s, "
            f"angular <= {self.max_angular_speed} rad/s"
        )

    def _filter_callback(self, raw_cmd: Twist):
        safe_cmd = Twist()

        # Check and clamp linear speed
        if raw_cmd.linear.x > self.max_linear_speed:
            self.get_logger().warn(
                f"Clamping linear speed from {raw_cmd.linear.x:.2f} to {self.max_linear_speed:.2f} m/s!"
            )
            safe_cmd.linear.x = self.max_linear_speed
        elif raw_cmd.linear.x < -self.max_linear_speed:
            safe_cmd.linear.x = -self.max_linear_speed
        else:
            safe_cmd.linear.x = raw_cmd.linear.x

        # Check and clamp angular speed
        if abs(raw_cmd.angular.z) > self.max_angular_speed:
            sign = 1.0 if raw_cmd.angular.z > 0 else -1.0
            safe_cmd.angular.z = sign * self.max_angular_speed
        else:
            safe_cmd.angular.z = raw_cmd.angular.z

        # Publish the safe command
        self.pub.publish(safe_cmd)


def main(args=None):
    rclpy.init(args=args)
    node = VelocityFilterNode()
    try:
        rclpy.spin(node)
    except (KeyboardInterrupt, ExternalShutdownException):
        node.get_logger().info("Filter node stopped.")
    finally:
        node.destroy_node()
        if rclpy.ok():
            rclpy.shutdown()


if __name__ == '__main__':
    main()
