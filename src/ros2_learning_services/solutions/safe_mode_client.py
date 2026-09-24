#!/usr/bin/env python3
"""
Solution to Lesson 03 Challenge:
Automated Safe Mode Client that validates state transitions and handles invalid commands.
"""

import time
import rclpy
from rclpy.executors import ExternalShutdownException
from rclpy.node import Node
from example_interfaces.srv import SetBool, Trigger


class SafeModeSequenceClient(Node):
    def __init__(self):
        super().__init__('safe_mode_sequence_client')
        self.cli_set_mode = self.create_client(SetBool, '/robot/set_run_mode')
        self.cli_pause = self.create_client(Trigger, '/robot/pause_mode')
        self.cli_resume = self.create_client(Trigger, '/robot/resume_mode')
        self.cli_reset = self.create_client(Trigger, '/robot/reset_mode')

    def wait_for_all_services(self, timeout: float = 3.0) -> bool:
        services = [
            (self.cli_set_mode, '/robot/set_run_mode'),
            (self.cli_pause, '/robot/pause_mode'),
            (self.cli_resume, '/robot/resume_mode'),
            (self.cli_reset, '/robot/reset_mode'),
        ]
        for cli, name in services:
            if not cli.wait_for_service(timeout_sec=timeout):
                self.get_logger().error(f"Service {name} not available!")
                return False
        return True

    def call_set_mode(self, activate: bool):
        req = SetBool.Request()
        req.data = activate
        future = self.cli_set_mode.call_async(req)
        rclpy.spin_until_future_complete(self, future)
        return future.result()

    def call_trigger(self, client):
        req = Trigger.Request()
        future = client.call_async(req)
        rclpy.spin_until_future_complete(self, future)
        return future.result()

    def run_sequence(self):
        self.get_logger().info("Starting automated state machine verification sequence...")

        # Step 1: RESET
        self.get_logger().info("--> Step 1: Sending RESET...")
        res = self.call_trigger(self.cli_reset)
        self.get_logger().info(f"    Result: {res.message}")

        # Step 2: START
        self.get_logger().info("--> Step 2: Sending START (True)...")
        res = self.call_set_mode(True)
        self.get_logger().info(f"    Result: {res.message}")

        # Step 3: PAUSE
        self.get_logger().info("--> Step 3: Sending PAUSE...")
        res = self.call_trigger(self.cli_pause)
        self.get_logger().info(f"    Result: {res.message}")

        # Step 4: RESUME
        self.get_logger().info("--> Step 4: Sending RESUME...")
        res = self.call_trigger(self.cli_resume)
        self.get_logger().info(f"    Result: {res.message}")

        # Step 5: STOP
        self.get_logger().info("--> Step 5: Sending STOP (False)...")
        res = self.call_set_mode(False)
        self.get_logger().info(f"    Result: {res.message}")

        # Step 6: Test Invalid Direct START from STOPPED
        self.get_logger().info("--> Step 6: Testing defensive error handling (START from STOPPED)...")
        res = self.call_set_mode(True)
        if not res.success:
            self.get_logger().info(f"    [PASSED] Server correctly rejected invalid transition: {res.message}")
        else:
            self.get_logger().error("    [FAILED] Server erroneously accepted invalid transition!")


def main(args=None):
    rclpy.init(args=args)
    client = SafeModeSequenceClient()
    try:
        if client.wait_for_all_services():
            client.run_sequence()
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
