#!/usr/bin/env python3
"""
Lesson 04: Move Distance Action Server (Python)
Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
"""

import time
import rclpy
from rclpy.node import Node
from rclpy.action import ActionServer, CancelResponse, GoalResponse
from rclpy.callback_groups import ReentrantCallbackGroup
from rclpy.executors import MultiThreadedExecutor, ExternalShutdownException
from ros2_learning_interfaces.action import MoveDistance


class MoveDistanceActionServer(Node):
    def __init__(self):
        super().__init__('move_distance_action_server')
        self._action_server = ActionServer(
            self,
            MoveDistance,
            'move_distance',
            execute_callback=self.execute_callback,
            goal_callback=self.goal_callback,
            cancel_callback=self.cancel_callback,
            callback_group=ReentrantCallbackGroup()
        )
        self.get_logger().info("Action Server 'move_distance' started (Python). Waiting for goals...")

    def goal_callback(self, goal_request):
        self.get_logger().info(
            f"Received goal request: Target={goal_request.target_distance} m at Speed={goal_request.speed} m/s"
        )
        if goal_request.target_distance <= 0.0 or goal_request.speed <= 0.0:
            self.get_logger().warn("Rejecting goal: target_distance and speed must be positive.")
            return GoalResponse.REJECT

        self.get_logger().info("Goal validated and ACCEPTED.")
        return GoalResponse.ACCEPT

    def cancel_callback(self, goal_handle):
        self.get_logger().warn("Received client request to CANCEL goal.")
        return CancelResponse.ACCEPT

    def execute_callback(self, goal_handle):
        target_dist = goal_handle.request.target_distance
        speed = goal_handle.request.speed
        current_dist = 0.0
        feedback_msg = MoveDistance.Feedback()
        result = MoveDistance.Result()

        self.get_logger().info(f"Executing goal: Moving {target_dist} m at {speed} m/s...")
        step_time = 0.25
        step_distance = speed * step_time

        while current_dist < target_dist:
            if goal_handle.is_cancel_requested:
                goal_handle.canceled()
                result.success = False
                result.total_distance = current_dist
                result.message = f"Movement aborted early at {current_dist:.2f} m by user cancellation."
                self.get_logger().warn(result.message)
                return result

            time.sleep(step_time)
            current_dist = min(current_dist + step_distance, target_dist)

            feedback_msg.current_distance = current_dist
            feedback_msg.percent_complete = (current_dist / target_dist) * 100.0
            goal_handle.publish_feedback(feedback_msg)
            self.get_logger().info(
                f"[FEEDBACK] Progress: {feedback_msg.current_distance:.2f}/{target_dist:.2f} m "
                f"({feedback_msg.percent_complete:.1f}%)"
            )

        goal_handle.succeed()
        result.success = True
        result.total_distance = current_dist
        result.message = f"Successfully reached target distance of {current_dist:.2f} meters."
        self.get_logger().info(f"[SUCCESS] {result.message}")
        return result


def main(args=None):
    rclpy.init(args=args)
    server = MoveDistanceActionServer()
    executor = MultiThreadedExecutor()
    executor.add_node(server)
    try:
        executor.spin()
    except (KeyboardInterrupt, ExternalShutdownException):
        pass
    finally:
        server.destroy_node()
        if rclpy.ok():
            rclpy.shutdown()


if __name__ == '__main__':
    main()
