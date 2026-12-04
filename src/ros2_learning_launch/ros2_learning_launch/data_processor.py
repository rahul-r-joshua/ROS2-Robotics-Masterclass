#!/usr/bin/env python3
"""
Lesson 06: Data Processor Node
Filters 'sensor/raw_data' using a 5-point moving average and publishes to 'sensor/filtered_data'.

Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
"""

import rclpy
from rclpy.executors import ExternalShutdownException
from rclpy.node import Node
from std_msgs.msg import Float32


class DataProcessor(Node):
    def __init__(self):
        super().__init__('data_processor')
        self.sub = self.create_subscription(Float32, 'sensor/raw_data', self._process_callback, 10)
        self.pub = self.create_publisher(Float32, 'sensor/filtered_data', 10)
        self.history = []
        self.get_logger().info("DataProcessor active. Filtering 'sensor/raw_data' -> 'sensor/filtered_data'")

    def _process_callback(self, msg: Float32):
        self.history.append(msg.data)
        if len(self.history) > 5:
            self.history.pop(0)

        avg_val = sum(self.history) / len(self.history)
        out_msg = Float32()
        out_msg.data = round(avg_val, 2)
        self.pub.publish(out_msg)
        self.get_logger().info(f"Processed: Raw={msg.data:.2f} m | 5-pt Moving Average={out_msg.data:.2f} m")


def main(args=None):
    rclpy.init(args=args)
    node = DataProcessor()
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
