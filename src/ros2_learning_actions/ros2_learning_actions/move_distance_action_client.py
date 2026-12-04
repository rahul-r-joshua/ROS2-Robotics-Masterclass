#!/usr/bin/env python3
"""
Lesson 04: Move Distance Action Client
Sends goal to 'move_distance', streams feedback, and prints final result.

Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
"""

import sys
import rclpy
from rclpy.node import Node
from rclpy.action import ActionClient
from rclpy.executors import ExternalShutdownException
from rclpy.utilities import remove_ros_args
from ros2_learning_interfaces.action import MoveDistance


class MoveDistanceActionClient(Node):
    def __init__(self):
        super().__init__('move_distance_action_client')
        self._action_client = ActionClient(self, MoveDistance, 'move_distance')
        self._goal_handle = None
        self.is_done = False

    def send_goal(self, target_distance: float = 5.0, speed: float = 1.0):
        self.get_logger().info("Waiting for action server 'move_distance'...")
        if not self._action_client.wait_for_server(timeout_sec=5.0):
            self.get_logger().error("Action server not available!")
            self.is_done = True
            return False

        goal_msg = MoveDistance.Goal()
        goal_msg.target_distance = float(target_distance)
        goal_msg.speed = float(speed)

        self.get_logger().info(f"Sending goal: {goal_msg.target_distance} m at {goal_msg.speed} m/s")

        send_goal_future = self._action_client.send_goal_async(
            goal_msg,
            feedback_callback=self.feedback_callback
        )
        send_goal_future.add_done_callback(self.goal_response_callback)
        return True

    def goal_response_callback(self, future):
        self._goal_handle = future.result()
        if not self._goal_handle.accepted:
            self.get_logger().error("Goal was REJECTED by server!")
            self.is_done = True
            return

        self.get_logger().info("Goal ACCEPTED by server, awaiting result...")
        get_result_future = self._goal_handle.get_result_async()
        get_result_future.add_done_callback(self.get_result_callback)

    def feedback_callback(self, feedback_msg):
        feedback = feedback_msg.feedback
        self.get_logger().info(
            f"[CLIENT FEEDBACK] Current Distance: {feedback.current_distance:.2f} m "
            f"({feedback.percent_complete:.1f}%)"
        )

    def get_result_callback(self, future):
        result = future.result().result
        status = future.result().status
        self.get_logger().info("==================================================")
        self.get_logger().info(f"Goal Finished with status code: {status}")
        self.get_logger().info(f"Success: {result.success}")
        self.get_logger().info(f"Total Distance: {result.total_distance:.2f} m")
        self.get_logger().info(f"Message: {result.message}")
        self.get_logger().info("==================================================")
        self.is_done = True


def main(args=None):
    rclpy.init(args=args)
    client = MoveDistanceActionClient()

    try:
        cli_args = remove_ros_args(sys.argv)
        dist = float(cli_args[1]) if len(cli_args) > 1 else 5.0
        spd = float(cli_args[2]) if len(cli_args) > 2 else 1.0
    except ValueError:
        client.get_logger().error("Invalid numerical argument. Usage: ros2 run ros2_learning_actions move_distance_action_client [distance] [speed]")
        client.destroy_node()
        rclpy.shutdown()
        return

    client.send_goal(dist, spd)
    try:
        while rclpy.ok() and not client.is_done:
            rclpy.spin_once(client, timeout_sec=0.1)
    except (KeyboardInterrupt, ExternalShutdownException):
        pass
    finally:
        client.destroy_node()
        if rclpy.ok():
            rclpy.shutdown()


if __name__ == '__main__':
    main()
