#!/usr/bin/env python3
"""
Lesson 03: Calculator Service Client
Sends an asynchronous request to 'add_two_ints' and handles the response future.

Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
"""

import sys
import rclpy
from rclpy.executors import ExternalShutdownException
from rclpy.node import Node
from rclpy.utilities import remove_ros_args
from example_interfaces.srv import AddTwoInts


class CalculatorClient(Node):
    def __init__(self):
        super().__init__('calculator_client')
        self.client = self.create_client(AddTwoInts, 'add_two_ints')

    def send_request(self, a: int, b: int):
        while rclpy.ok() and not self.client.wait_for_service(timeout_sec=1.0):
            self.get_logger().info("Service 'add_two_ints' not available, waiting...")

        if not rclpy.ok():
            return None

        request = AddTwoInts.Request()
        request.a = a
        request.b = b

        self.get_logger().info(f"Sending request: {a} + {b}...")
        future = self.client.call_async(request)
        return future


def main(args=None):
    rclpy.init(args=args)
    client_node = CalculatorClient()

    try:
        cli_args = remove_ros_args(sys.argv)
        try:
            a = int(cli_args[1]) if len(cli_args) > 1 else 15
            b = int(cli_args[2]) if len(cli_args) > 2 else 27
        except ValueError:
            client_node.get_logger().error("Arguments must be integers: calculator_client <a> <b>")
            return

        future = client_node.send_request(a, b)
        if future is None:
            return
        rclpy.spin_until_future_complete(client_node, future)

        if future.result() is not None:
            client_node.get_logger().info(f"Response Received: {a} + {b} = {future.result().sum}")
        else:
            client_node.get_logger().error(f"Service call failed: {future.exception()}")
    except (KeyboardInterrupt, ExternalShutdownException):
        pass
    finally:
        try:
            client_node.destroy_node()
        except Exception:
            pass
        if rclpy.ok():
            rclpy.shutdown()


if __name__ == '__main__':
    main()
