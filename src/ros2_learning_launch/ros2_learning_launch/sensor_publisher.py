#!/usr/bin/env python3
"""
Lesson 06: Sensor Publisher Node
Publishes raw distance sensor data on 'sensor/raw_data'.
"""

import random
import rclpy
from rclpy.executors import ExternalShutdownException
from rclpy.node import Node
from std_msgs.msg import Float32


class SensorPublisher(Node):
    def __init__(self):
        super().__init__('sensor_publisher')
        self.declare_parameter('publish_rate', 2.0)
        self.declare_parameter('sensor_name', 'sonar_range')

        rate = self.get_parameter('publish_rate').value
        self.sensor_name = self.get_parameter('sensor_name').value

        self.publisher_ = self.create_publisher(Float32, 'sensor/raw_data', 10)
        self.timer = self.create_timer(1.0 / rate, self._timer_callback)
        self.get_logger().info(f"SensorPublisher '{self.sensor_name}' publishing on 'sensor/raw_data' at {rate} Hz")

    def _timer_callback(self):
        msg = Float32()
        msg.data = round(random.uniform(1.0, 5.0), 2)
        self.publisher_.publish(msg)
        self.get_logger().info(f"[{self.sensor_name}] Raw reading: {msg.data:.2f} m")


def main(args=None):
    rclpy.init(args=args)
    node = SensorPublisher()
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
