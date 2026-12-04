#!/usr/bin/env python3
"""
Solution to Lesson 10 Capstone Challenge:
Autonomous Safety Watchdog Node.
Monitors /robot/status telemetry and triggers emergency stop
if battery drops below safety threshold (e.g. 20%) or anomalous state occurs.

Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
"""

import rclpy
from rclpy.executors import ExternalShutdownException
from rclpy.node import Node
from rclpy.qos import QoSProfile, QoSDurabilityPolicy, QoSReliabilityPolicy
from ros2_learning_interfaces.msg import RobotStatus
from ros2_learning_interfaces.srv import SetRobotMode


class CapstoneSafetyWatchdog(Node):
    def __init__(self, critical_battery: float = 20.0):
        super().__init__('capstone_safety_watchdog')
        self.declare_parameter('critical_battery', critical_battery)
        self.critical_battery = float(self.get_parameter('critical_battery').value)
        self.e_stop_sent = False

        status_qos = QoSProfile(
            depth=1,
            durability=QoSDurabilityPolicy.TRANSIENT_LOCAL,
            reliability=QoSReliabilityPolicy.RELIABLE
        )
        self.sub = self.create_subscription(
            RobotStatus,
            '/robot/status',
            self._status_cb,
            status_qos
        )
        self.cli_estop = self.create_client(SetRobotMode, '/robot/set_mode')
        self.get_logger().info(f"Safety Watchdog active. Critical battery threshold: {self.critical_battery}%")

    def _status_cb(self, msg: RobotStatus):
        if not msg.emergency_stop and msg.battery_percentage > self.critical_battery:
            self.e_stop_sent = False
        if msg.battery_percentage <= self.critical_battery and not self.e_stop_sent and not msg.emergency_stop:
            self.get_logger().error(
                f"[WATCHDOG] Battery critically low ({msg.battery_percentage:.1f}%)! Enforcing EMERGENCY STOP!"
            )
            self._trigger_estop()

    def _trigger_estop(self):
        if not self.cli_estop.service_is_ready():
            return

        req = SetRobotMode.Request()
        req.mode = 'EMERGENCY_STOP'
        self.e_stop_sent = True
        future = self.cli_estop.call_async(req)
        future.add_done_callback(self._estop_response)

    def _estop_response(self, future):
        try:
            res = future.result()
        except Exception:
            self.e_stop_sent = False
            return
        if res and res.success:
            self.get_logger().warn(f"[WATCHDOG CONFIRMED] Robot halted: {res.message}")
        else:
            self.e_stop_sent = False


def main(args=None):
    rclpy.init(args=args)
    node = CapstoneSafetyWatchdog()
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
