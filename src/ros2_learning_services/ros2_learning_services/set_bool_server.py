#!/usr/bin/env python3
"""
Lesson 03: Standard SetBool Service Server
Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/

Demonstrates direct request/response communication using the standard
example_interfaces/srv/SetBool interface on service '/robot/set_run_mode'.

Semantic Definition:
- request.data = True  -> Enable run mode (energize drives)
- request.data = False -> Disable run mode (safe standby)
"""

import rclpy
from rclpy.executors import ExternalShutdownException
from rclpy.node import Node
from example_interfaces.srv import SetBool


class SetBoolServer(Node):
    """A minimal service server exposing /robot/set_run_mode using example_interfaces/srv/SetBool."""

    def __init__(self):
        super().__init__('set_bool_server')
        self.is_run_mode_enabled = False

        # Expose primary and alias service names
        self.srv = self.create_service(
            SetBool,
            '/robot/set_run_mode',
            self._handle_set_run_mode
        )
        self.srv_alias = self.create_service(
            SetBool,
            '/robot/set_mode',
            self._handle_set_run_mode
        )
        self.get_logger().info("SetBoolServer online. Exposing services: '/robot/set_run_mode' & '/robot/set_mode' [example_interfaces/srv/SetBool]")
        self.get_logger().info(f"Initial run mode state: {self.is_run_mode_enabled}")

    def _handle_set_run_mode(self, request: SetBool.Request, response: SetBool.Response) -> SetBool.Response:
        self.is_run_mode_enabled = request.data
        response.success = True

        if self.is_run_mode_enabled:
            response.message = "Run mode ENABLED (data=True). Motors energized and ready for motion."
            self.get_logger().info("[SERVICE CALL] Received data=True -> Run mode ENABLED.")
        else:
            response.message = "Run mode DISABLED (data=False). Motors placed into safe standby."
            self.get_logger().info("[SERVICE CALL] Received data=False -> Run mode DISABLED.")

        return response


def main(args=None):
    rclpy.init(args=args)
    node = SetBoolServer()

    try:
        rclpy.spin(node)
    except (KeyboardInterrupt, ExternalShutdownException):
        pass
    finally:
        node.destroy_node()
        if rclpy.ok():
            rclpy.shutdown()


if __name__ == '__main__':
    main()
