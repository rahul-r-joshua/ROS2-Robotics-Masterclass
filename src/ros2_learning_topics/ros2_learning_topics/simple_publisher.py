#!/usr/bin/env python3
"""
Lesson 02: Simple Publisher
Publishes std_msgs/msg/String messages periodically over topic '/chatter'.

Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
"""

import rclpy
from rclpy.executors import ExternalShutdownException
from rclpy.node import Node
from std_msgs.msg import String


class SimplePublisher(Node):
    def __init__(self, publish_rate_hz: float = 2.0):
        super().__init__('simple_publisher')
        self.count = 0
        self.topic_name = '/chatter'

        # Create a publisher on topic '/chatter' with queue depth 10
        self.publisher_ = self.create_publisher(String, self.topic_name, 10)

        # Periodic timer based on requested frequency
        timer_period = 1.0 / publish_rate_hz
        self.timer = self.create_timer(timer_period, self._publish_message)
        self.get_logger().info(
            f"SimplePublisher initialized. Publishing on '{self.topic_name}' at {publish_rate_hz} Hz."
        )

    def _publish_message(self):
        msg = String()
        self.count += 1
        msg.data = f"Hello ROS 2 World: message #{self.count}"
        self.publisher_.publish(msg)
        self.get_logger().info(f"Published: '{msg.data}'")


def main(args=None):
    rclpy.init(args=args)
    node = SimplePublisher()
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
