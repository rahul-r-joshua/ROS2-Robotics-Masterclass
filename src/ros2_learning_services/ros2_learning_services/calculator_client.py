#!/usr/bin/env python3
"""
Lesson 03: Calculator Service Client
Sends an asynchronous request to 'add_two_ints' and handles the response future.
"""

import sys
import rclpy
from rclpy.node import Node
from example_interfaces.srv import AddTwoInts


class CalculatorClient(Node):
    def __init__(self):
        super().__init__('calculator_client')
        self.client = self.create_client(AddTwoInts, 'add_two_ints')

    def send_request(self, a: int, b: int):
        while not self.client.wait_for_service(timeout_sec=1.0):
            self.get_logger().info("Service 'add_two_ints' not available, waiting...")

        request = AddTwoInts.Request()
        request.a = a
        request.b = b

        self.get_logger().info(f"Sending request: {a} + {b}...")
        future = self.client.call_async(request)
        return future


def main(args=None):
    rclpy.init(args=args)
    client_node = CalculatorClient()

    a = int(sys.argv[1]) if len(sys.argv) > 1 else 15
    b = int(sys.argv[2]) if len(sys.argv) > 2 else 27

    future = client_node.send_request(a, b)
    rclpy.spin_until_future_complete(client_node, future)

    if future.result() is not None:
        client_node.get_logger().info(f"Response Received: {a} + {b} = {future.result().sum}")
    else:
        client_node.get_logger().error(f"Service call failed: {future.exception()}")

    client_node.destroy_node()
    rclpy.shutdown()


if __name__ == '__main__':
    main()
