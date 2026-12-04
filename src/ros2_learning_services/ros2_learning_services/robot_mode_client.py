#!/usr/bin/env python3
"""
Lesson 03: Robot Mode Client
Sends commands (START, STOP, PAUSE, RESUME, RESET) to the RobotModeServer.

Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
"""

import sys
import rclpy
from rclpy.executors import ExternalShutdownException
from rclpy.node import Node
from example_interfaces.srv import SetBool, Trigger


class RobotModeClient(Node):
    def __init__(self):
        super().__init__('robot_mode_client')
        self.cli_set_mode = self.create_client(SetBool, '/robot/set_run_mode')
        self.cli_pause = self.create_client(Trigger, '/robot/pause_mode')
        self.cli_resume = self.create_client(Trigger, '/robot/resume_mode')
        self.cli_reset = self.create_client(Trigger, '/robot/reset_mode')

    def send_command(self, cmd: str):
        cmd = cmd.upper()
        if cmd == 'START':
            return self._call_set_mode(True)
        elif cmd == 'STOP':
            return self._call_set_mode(False)
        elif cmd == 'PAUSE':
            return self._call_trigger(self.cli_pause, '/robot/pause_mode')
        elif cmd == 'RESUME':
            return self._call_trigger(self.cli_resume, '/robot/resume_mode')
        elif cmd == 'RESET':
            return self._call_trigger(self.cli_reset, '/robot/reset_mode')
        else:
            self.get_logger().error(
                f"Unknown command '{cmd}'. Supported: START, STOP, PAUSE, RESUME, RESET"
            )
            return None

    def _call_set_mode(self, activate: bool):
        if not self.cli_set_mode.wait_for_service(timeout_sec=2.0):
            self.get_logger().error("Service /robot/set_run_mode unavailable!")
            return None
        req = SetBool.Request()
        req.data = activate
        return self.cli_set_mode.call_async(req)

    def _call_trigger(self, client, srv_name: str):
        if not client.wait_for_service(timeout_sec=2.0):
            self.get_logger().error(f"Service {srv_name} unavailable!")
            return None
        req = Trigger.Request()
        return client.call_async(req)


def main(args=None):
    rclpy.init(args=args)
    client = RobotModeClient()

    cmd = sys.argv[1] if len(sys.argv) > 1 else 'START'
    future = client.send_command(cmd)

    if future:
        try:
            rclpy.spin_until_future_complete(client, future)
            resp = future.result()
            if resp:
                status_text = "SUCCESS" if resp.success else "FAILED"
                client.get_logger().info(f"[{status_text}] Response: {resp.message}")
            else:
                client.get_logger().error(f"Failed to receive response: {future.exception()}")
        except (KeyboardInterrupt, ExternalShutdownException):
            pass

    try:
        client.destroy_node()
    except Exception:
        pass
    if rclpy.ok():
        rclpy.shutdown()


if __name__ == '__main__':
    main()
