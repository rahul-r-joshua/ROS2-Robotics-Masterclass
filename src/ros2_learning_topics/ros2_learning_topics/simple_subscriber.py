#!/usr/bin/env python3
"""
Lesson 02: Simple Subscriber
Listens to std_msgs/msg/String messages on topic '/chatter' and logs them.

Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
"""

import rclpy
from rclpy.executors import ExternalShutdownException
from rclpy.node import Node
from std_msgs.msg import String


class SimpleSubscriber(Node):
    def __init__(self):
        super().__init__('simple_subscriber')
        self.topic_name = '/chatter'
        self.message_count = 0

        # Create subscription with matching queue depth
        self.subscription = self.create_subscription(
            String,
            self.topic_name,
            self._listener_callback,
            10
        )
        self.get_logger().info(f"SimpleSubscriber listening on '{self.topic_name}'...")

    def _listener_callback(self, msg: String):
        self.message_count += 1
        self.get_logger().info(f"Received #{self.message_count}: '{msg.data}'")


def main(args=None):
    rclpy.init(args=args)
    node = SimpleSubscriber()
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
