#!/usr/bin/env python3
"""
Solution to Lesson 08 Challenge:
Battery Guard Node.
Subscribes to '/robot/status', and automatically invokes '/robot/set_custom_mode'
to switch to 'CHARGING' when battery drops below 15.0%.

Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
"""

import rclpy
from rclpy.executors import ExternalShutdownException
from rclpy.node import Node
from ros2_learning_interfaces.msg import RobotStatus
from ros2_learning_interfaces.srv import SetRobotMode


class BatteryGuardNode(Node):
    def __init__(self, low_battery_threshold: float = 15.0):
        super().__init__('battery_guard_node')
        self.threshold = low_battery_threshold
        self.charge_requested = False

        self.sub = self.create_subscription(RobotStatus, '/robot/status', self._status_cb, 10)
        self.cli = self.create_client(SetRobotMode, '/robot/set_custom_mode')

        self.get_logger().info(f"BatteryGuardNode active. Monitoring threshold: {self.threshold}%")

    def _status_cb(self, msg: RobotStatus):
        if msg.battery_percentage <= self.threshold and not self.charge_requested:
            self.get_logger().warn(
                f"Battery level critically low ({msg.battery_percentage:.1f}%)! Requesting CHARGING mode..."
            )
            self._request_charge_mode()

    def _request_charge_mode(self):
        if not self.cli.service_is_ready():
            self.get_logger().error("Mode service not available to trigger charging!")
            return

        req = SetRobotMode.Request()
        req.mode = 'CHARGING'
        self.charge_requested = True
        future = self.cli.call_async(req)
        future.add_done_callback(self._charge_response_cb)

    def _charge_response_cb(self, future):
        try:
            res = future.result()
        except Exception as exc:
            self.charge_requested = False
            self.get_logger().error(f"Service call failed: {exc}")
            return
        if res and res.success:
            self.get_logger().info(f"Mode change confirmed: {res.message}")
        else:
            self.charge_requested = False
            self.get_logger().error("Failed to transition robot into CHARGING mode!")


def main(args=None):
    rclpy.init(args=args)
    node = BatteryGuardNode()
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
