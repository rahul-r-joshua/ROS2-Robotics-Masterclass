#!/usr/bin/env python3
"""
Lesson 10 Capstone: Emergency Stop & Recovery Client Utility
Calls /robot/set_mode with EMERGENCY_STOP or RESET to manage robot safety.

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
from ros2_learning_interfaces.srv import SetRobotMode


class EmergencyStopClient(Node):
    def __init__(self):
        super().__init__('emergency_stop_client')
        self.cli = self.create_client(SetRobotMode, '/robot/set_mode')

    def trigger(self, cmd: str = 'EMERGENCY_STOP'):
        if not self.cli.wait_for_service(timeout_sec=2.0):
            self.get_logger().error("Robot mode service /robot/set_mode not reachable!")
            return

        req = SetRobotMode.Request()
        req.mode = cmd
        future = self.cli.call_async(req)
        rclpy.spin_until_future_complete(self, future, timeout_sec=5.0)
        res = future.result() if future.done() else None
        if res and res.success:
            if cmd.upper() == 'EMERGENCY_STOP':
                self.get_logger().error(f"[E-STOP TRIGGERED] {res.message}")
            else:
                self.get_logger().info(f"[SUCCESS] {res.message}")
        else:
            self.get_logger().warn(f"[COMMAND REJECTED] {res.message if res else 'No response'}")


def main(args=None):
    rclpy.init(args=args)
    client = EmergencyStopClient()
    cli_args = remove_ros_args(sys.argv)
    cmd = cli_args[1] if len(cli_args) > 1 else 'EMERGENCY_STOP'
    try:
        client.trigger(cmd)
    except (KeyboardInterrupt, ExternalShutdownException):
        pass
    finally:
        try:
            client.destroy_node()
        except Exception:
            pass
        if rclpy.ok():
            rclpy.shutdown()


if __name__ == '__main__':
    main()
