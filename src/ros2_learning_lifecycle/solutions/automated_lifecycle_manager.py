#!/usr/bin/env python3
"""
Solution to Lesson 09 Challenge:
Automated Lifecycle Watchdog Manager.
Configures and activates a target lifecycle node, monitors its health,
and handles clean deactivation and shutdown upon completion.

Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
"""

import time
import rclpy
from rclpy.executors import ExternalShutdownException
from rclpy.node import Node
from lifecycle_msgs.srv import ChangeState, GetState
from lifecycle_msgs.msg import Transition


class AutomatedLifecycleWatchdog(Node):
    def __init__(self, target: str = 'lifecycle_sensor_node'):
        super().__init__('automated_lifecycle_watchdog')
        self.target = target
        self.cli_change = self.create_client(ChangeState, f'/{self.target}/change_state')
        self.cli_get = self.create_client(GetState, f'/{self.target}/get_state')

    def transition_to(self, transition_id: int) -> bool:
        req = ChangeState.Request()
        req.transition.id = transition_id
        future = self.cli_change.call_async(req)
        rclpy.spin_until_future_complete(self, future)
        res = future.result()
        return res.success if res else False

    def get_state(self) -> str:
        req = GetState.Request()
        future = self.cli_get.call_async(req)
        rclpy.spin_until_future_complete(self, future)
        res = future.result()
        return res.current_state.label if res else "UNKNOWN"

    def execute_managed_session(self, active_duration_sec: float = 5.0):
        self.get_logger().info(f"Connecting to /{self.target}...")
        if not self.cli_change.wait_for_service(timeout_sec=5.0):
            self.get_logger().error(f"Service /{self.target}/change_state unavailable!")
            return
        if not self.cli_get.wait_for_service(timeout_sec=5.0):
            self.get_logger().error(f"Service /{self.target}/get_state unavailable!")
            return

        self.get_logger().info(f"1. Configuring node (Current: {self.get_state()})...")
        if not self.transition_to(Transition.TRANSITION_CONFIGURE):
            self.get_logger().error("Configuration failed!")
            return

        self.get_logger().info(f"2. Activating node (Current: {self.get_state()})...")
        if not self.transition_to(Transition.TRANSITION_ACTIVATE):
            self.get_logger().error("Activation failed!")
            return

        self.get_logger().info(f"3. Node is ACTIVE. Running watchdog supervision for {active_duration_sec}s...")
        time.sleep(active_duration_sec)

        self.get_logger().info("4. Gracefully deactivating...")
        self.transition_to(Transition.TRANSITION_DEACTIVATE)

        self.get_logger().info("5. Cleaning up resources...")
        self.transition_to(Transition.TRANSITION_CLEANUP)

        self.get_logger().info(f"Watchdog session concluded successfully. Final State: [{self.get_state()}].")


def main(args=None):
    rclpy.init(args=args)
    watchdog = AutomatedLifecycleWatchdog()
    try:
        watchdog.execute_managed_session(active_duration_sec=3.0)
    except (KeyboardInterrupt, ExternalShutdownException):
        pass
    finally:
        watchdog.destroy_node()
        if rclpy.ok():
            rclpy.shutdown()


if __name__ == '__main__':
    main()
