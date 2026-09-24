#!/usr/bin/env python3
"""
Lesson 10 Capstone: Mission Manager Node
Orchestrates delivery mission:
IDLE -> START -> MOVE TO DELIVERY POINT -> DELIVER -> RETURN -> COMPLETE
Monitors /robot/status and coordinates /robot/set_mode and /robot/delivery_task.
"""

import time
import rclpy
from rclpy.executors import ExternalShutdownException
from rclpy.node import Node
from rclpy.action import ActionClient
from rclpy.callback_groups import ReentrantCallbackGroup
from rclpy.qos import QoSProfile, QoSDurabilityPolicy, QoSReliabilityPolicy
from ros2_learning_interfaces.msg import RobotStatus
from ros2_learning_interfaces.srv import SetRobotMode
from ros2_learning_interfaces.action import ExecuteTask


class MissionManagerNode(Node):
    def __init__(self):
        super().__init__('mission_manager_node')

        self.declare_parameter('auto_start', True)
        self.auto_start = self.get_parameter('auto_start').value

        self.cb_group = ReentrantCallbackGroup()

        # Telemetry subscriber (Transient Local QoS)
        status_qos = QoSProfile(
            depth=1,
            durability=QoSDurabilityPolicy.TRANSIENT_LOCAL,
            reliability=QoSReliabilityPolicy.RELIABLE
        )
        self.sub_status = self.create_subscription(
            RobotStatus,
            '/robot/status',
            self._status_callback,
            status_qos,
            callback_group=self.cb_group
        )

        # Mode service client
        self.cli_mode = self.create_client(
            SetRobotMode,
            '/robot/set_mode',
            callback_group=self.cb_group
        )

        # Delivery action client
        self.action_client = ActionClient(
            self,
            ExecuteTask,
            '/robot/delivery_task',
            callback_group=self.cb_group
        )

        self.last_status = None
        self.mission_started = False
        self.get_logger().info("[MISSION] Mission Manager ready. Waiting for robot telemetry...")

        if self.auto_start:
            self.timer = self.create_timer(1.0, self._start_mission_sequence)

    def _status_callback(self, msg: RobotStatus):
        self.last_status = msg

    def _start_mission_sequence(self):
        if self.mission_started:
            return
        if self.last_status is None:
            return

        self.mission_started = True
        self.timer.cancel()

        self.get_logger().info("[MISSION] Starting delivery")
        
        # 1. Set mode to RUNNING
        if not self._set_robot_mode('RUNNING'):
            self.get_logger().error("[MISSION] Failed to set RUNNING mode. Aborting mission.")
            return

        # 2. Command robot: MOVE TO DELIVERY POINT
        self.get_logger().info("[MISSION] Dispatching movement to customer delivery point...")
        success = self._execute_task_blocking("MOVE_TO_DELIVERY_POINT", 5.0)
        if not success:
            self.get_logger().error("[MISSION] Delivery movement failed or was cancelled.")
            return

        # 3. Simulate package drop-off (DELIVER)
        self._set_robot_mode('DELIVERING')
        self.get_logger().info("[MISSION] Delivery complete")
        time.sleep(1.0)

        # 4. Command robot: RETURN TO BASE
        self._set_robot_mode('RUNNING')
        self.get_logger().info("[MISSION] Returning to base")
        return_success = self._execute_task_blocking("RETURN_TO_BASE", 5.0)
        if not return_success:
            self.get_logger().error("[MISSION] Return leg failed or was cancelled.")
            return

        # 5. Mission Accomplished
        self._set_robot_mode('IDLE')
        self.get_logger().info("==================================================")
        self.get_logger().info("[MISSION] COMPLETE - Robot safely docked at base!")
        self.get_logger().info("==================================================")

    def _set_robot_mode(self, mode: str) -> bool:
        if not self.cli_mode.wait_for_service(timeout_sec=3.0):
            return False
        req = SetRobotMode.Request()
        req.mode = mode
        future = self.cli_mode.call_async(req)
        rclpy.spin_until_future_complete(self, future)
        res = future.result()
        return res.success if res else False

    def _execute_task_blocking(self, task_name: str, duration: float) -> bool:
        if not self.action_client.wait_for_server(timeout_sec=5.0):
            return False

        goal = ExecuteTask.Goal()
        goal.task_name = task_name
        goal.duration = duration

        future = self.action_client.send_goal_async(goal)
        rclpy.spin_until_future_complete(self, future)
        goal_handle = future.result()

        if not goal_handle.accepted:
            return False

        res_future = goal_handle.get_result_async()
        rclpy.spin_until_future_complete(self, res_future)
        result = res_future.result()
        return result.result.success


def main(args=None):
    rclpy.init(args=args)
    node = MissionManagerNode()
    try:
        rclpy.spin(node)
    except (KeyboardInterrupt, ExternalShutdownException):
        pass
    finally:
        try:
            node.destroy_node()
        except Exception:
            pass
        if rclpy.ok():
            rclpy.shutdown()


if __name__ == '__main__':
    main()
