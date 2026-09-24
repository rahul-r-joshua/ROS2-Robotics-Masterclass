#!/usr/bin/env python3
"""
Solution to Lesson 04 Challenge:
Action Client with Preemptive Cancellation (Python).
Sends a goal, monitors feedback, and cancels at specified threshold.

Author: Rahul Ramasamy
"""

import sys
import rclpy
from rclpy.node import Node
from rclpy.action import ActionClient
from rclpy.executors import ExternalShutdownException
from ros2_learning_interfaces.action import MoveDistance


class CancelActionClient(Node):
    def __init__(self, target_dist: float = 10.0, cancel_at: float = 4.0):
        super().__init__('cancel_action_client')
        self._action_client = ActionClient(self, MoveDistance, 'move_distance')
        self.target_dist = target_dist
        self.cancel_at = cancel_at
        self._goal_handle = None
        self._cancel_sent = False

    def start(self):
        self.get_logger().info("Waiting for action server 'move_distance'...")
        self._action_client.wait_for_server()

        goal_msg = MoveDistance.Goal()
        goal_msg.target_distance = self.target_dist
        goal_msg.speed = 1.0

        self.get_logger().info(f"Dispatching goal: {self.target_dist} m (Will cancel at {self.cancel_at} m)...")
        send_future = self._action_client.send_goal_async(
            goal_msg,
            feedback_callback=self._feedback_callback
        )
        send_future.add_done_callback(self._goal_response_callback)

    def _goal_response_callback(self, future):
        self._goal_handle = future.result()
        if not self._goal_handle.accepted:
            self.get_logger().error("Goal rejected by server.")
            return

        self.get_logger().info("Goal accepted. Tracking feedback for cancellation threshold...")
        res_future = self._goal_handle.get_result_async()
        res_future.add_done_callback(self._result_callback)

    def _feedback_callback(self, feedback_msg):
        feedback = feedback_msg.feedback
        self.get_logger().info(f"Progress: {feedback.current_distance:.2f} m")

        if feedback.current_distance >= self.cancel_at and not self._cancel_sent:
            self._cancel_sent = True
            self.get_logger().warn(f"Threshold {self.cancel_at} m reached! Sending CANCEL request...")
            cancel_future = self._goal_handle.cancel_goal_async()
            cancel_future.add_done_callback(self._cancel_response_callback)

    def _cancel_response_callback(self, future):
        cancel_response = future.result()
        if len(cancel_response.goals_canceling) > 0:
            self.get_logger().info("Cancellation request accepted by server!")
        else:
            self.get_logger().warn("Cancellation request was not accepted.")

    def _result_callback(self, future):
        res = future.result().result
        status = future.result().status
        self.get_logger().info(f"Action Completed. Final status: {status}, Message: '{res.message}'")
        rclpy.shutdown()


def main(args=None):
    rclpy.init(args=args)
    target = float(sys.argv[1]) if len(sys.argv) > 1 else 10.0
    cancel_at = float(sys.argv[2]) if len(sys.argv) > 2 else 4.0
    client = CancelActionClient(target_dist=target, cancel_at=cancel_at)
    client.start()
    try:
        rclpy.spin(client)
    except (KeyboardInterrupt, ExternalShutdownException):
        pass
    finally:
        client.destroy_node()
        if rclpy.ok():
            rclpy.shutdown()


if __name__ == '__main__':
    main()
