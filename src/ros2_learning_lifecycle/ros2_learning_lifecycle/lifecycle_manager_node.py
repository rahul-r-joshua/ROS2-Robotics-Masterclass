#!/usr/bin/env python3
"""
Lesson 09: Lifecycle Manager Node
Programmatically orchestrates the lifecycle state machine of 'lifecycle_sensor_node'
via standard ROS 2 lifecycle services:
- configure (transition id: 1)
- activate  (transition id: 3)
- deactivate (transition id: 4)
- cleanup   (transition id: 2)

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


class LifecycleManagerNode(Node):
    def __init__(self, target_node: str = 'lifecycle_sensor_node'):
        super().__init__('lifecycle_manager_node')
        self.target = target_node

        self.change_state_cli = self.create_client(ChangeState, f'/{self.target}/change_state')
        self.get_state_cli = self.create_client(GetState, f'/{self.target}/get_state')
        self.get_logger().info(f"LifecycleManagerNode initialized targeting '/{self.target}'.")

    def wait_for_services(self, timeout: float = 5.0) -> bool:
        if not self.change_state_cli.wait_for_service(timeout_sec=timeout):
            self.get_logger().error(f"Service /{self.target}/change_state unavailable!")
            return False
        if not self.get_state_cli.wait_for_service(timeout_sec=timeout):
            self.get_logger().error(f"Service /{self.target}/get_state unavailable!")
            return False
        return True

    def get_current_state(self) -> str:
        req = GetState.Request()
        future = self.get_state_cli.call_async(req)
        rclpy.spin_until_future_complete(self, future)
        res = future.result()
        return res.current_state.label if res else "UNKNOWN"

    def trigger_transition(self, transition_id: int, label: str):
        self.get_logger().info(f"Triggering transition '{label}' (id={transition_id})...")
        req = ChangeState.Request()
        req.transition.id = transition_id
        future = self.change_state_cli.call_async(req)
        rclpy.spin_until_future_complete(self, future)
        res = future.result()
        if res and res.success:
            self.get_logger().info(f"[SUCCESS] Node '{self.target}' is now [{self.get_current_state()}].")
        else:
            self.get_logger().error(f"[FAILED] Transition '{label}' rejected!")

    def run_managed_lifecycle_demo(self):
        self.get_logger().info("==================================================")
        self.get_logger().info("Beginning Automated Lifecycle Demonstration")
        self.get_logger().info(f"Initial State: [{self.get_current_state()}]")
        self.get_logger().info("==================================================")

        # 1. Configure
        time.sleep(1.0)
        self.trigger_transition(Transition.TRANSITION_CONFIGURE, "CONFIGURE")

        # 2. Activate
        time.sleep(1.0)
        self.trigger_transition(Transition.TRANSITION_ACTIVATE, "ACTIVATE")

        # Let it publish actively for 4 seconds
        self.get_logger().info("Sensor is ACTIVE. Gathering telemetry for 4 seconds...")
        time.sleep(4.0)

        # 3. Deactivate
        self.trigger_transition(Transition.TRANSITION_DEACTIVATE, "DEACTIVATE")
        self.get_logger().info("Sensor is INACTIVE. Telemetry paused for 2 seconds...")
        time.sleep(2.0)

        # 4. Cleanup
        self.trigger_transition(Transition.TRANSITION_CLEANUP, "CLEANUP")
        self.get_logger().info("Demo finished. Sensor reset to UNCONFIGURED.")


def main(args=None):
    rclpy.init(args=args)
    manager = LifecycleManagerNode()
    try:
        if manager.wait_for_services():
            manager.run_managed_lifecycle_demo()
    except (KeyboardInterrupt, ExternalShutdownException):
        pass
    finally:
        manager.destroy_node()
        if rclpy.ok():
            rclpy.shutdown()


if __name__ == '__main__':
    main()
