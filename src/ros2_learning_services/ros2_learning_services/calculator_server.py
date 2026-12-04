#!/usr/bin/env python3
"""
Lesson 03: Calculator Service Server
Implements example_interfaces/srv/AddTwoInts to teach synchronous/asynchronous RPC.

Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
"""

import rclpy
from rclpy.executors import ExternalShutdownException
from rclpy.node import Node
from example_interfaces.srv import AddTwoInts


class CalculatorServer(Node):
    def __init__(self):
        super().__init__('calculator_server')
        self.srv = self.create_service(
            AddTwoInts,
            'add_two_ints',
            self._add_two_ints_callback
        )
        self.get_logger().info("Calculator Service Server ready on service 'add_two_ints'.")

    def _add_two_ints_callback(self, request, response):
        response.sum = request.a + request.b
        self.get_logger().info(f"Received Request: a={request.a}, b={request.b} -> Returning sum={response.sum}")
        return response


def main(args=None):
    rclpy.init(args=args)
    node = CalculatorServer()
    try:
        rclpy.spin(node)
    except (KeyboardInterrupt, ExternalShutdownException):
        node.get_logger().info("Calculator Server shutting down...")
    finally:
        node.destroy_node()
        if rclpy.ok():
            rclpy.shutdown()


if __name__ == '__main__':
    main()
