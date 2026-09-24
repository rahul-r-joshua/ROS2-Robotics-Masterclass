#!/usr/bin/env python3
"""
Solution to Lesson 10 Capstone Challenge:
Autonomous Safety Watchdog Node.
Monitors /robot/status telemetry and triggers emergency stop
if battery drops below safety threshold (e.g. 20%) or anomalous state occurs.
"""

import rclpy
from rclpy.node import Node
from rclpy.qos import QoSProfile, QoSDurabilityPolicy, QoSReliabilityPolicy
from ros2_learning_interfaces.msg import RobotStatus
from ros2_learning_interfaces.srv import SetRobotMode


class CapstoneSafetyWatchdog(Node):
    def __init__(self, critical_battery: float = 20.0):
        super().__init__('capstone_safety_watchdog')
        self.critical_battery = critical_battery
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
        if msg.battery_percentage <= self.critical_battery and not self.e_stop_sent and not msg.emergency_stop:
            self.get_logger().error(
                f"[WATCHDOG] Battery critically low ({msg.battery_percentage:.1f}%)! Enforcing EMERGENCY STOP!"
            )
            self._trigger_estop()

    def _trigger_estop(self):
        if not self.cli_estop.wait_for_service(timeout_sec=2.0):
            return

        req = SetRobotMode.Request()
        req.mode = 'EMERGENCY_STOP'
        self.e_stop_sent = True
        future = self.cli_estop.call_async(req)
        future.add_done_callback(self._estop_response)

    def _estop_response(self, future):
        res = future.result()
        if res and res.success:
            self.get_logger().warn(f"[WATCHDOG CONFIRMED] Robot halted: {res.message}")


def main(args=None):
    rclpy.init(args=args)
    node = CapstoneSafetyWatchdog()
    try:
        rclpy.spin(node)
    except KeyboardInterrupt:
        pass
    finally:
        node.destroy_node()
        if rclpy.ok():
            rclpy.shutdown()


if __name__ == '__main__':
    main()
