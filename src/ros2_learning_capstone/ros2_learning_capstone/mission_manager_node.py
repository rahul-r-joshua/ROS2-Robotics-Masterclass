#!/usr/bin/env python3
"""
Lesson 10 Capstone: Mission Manager Node
Orchestrates delivery mission:
IDLE -> START -> MOVE TO DELIVERY POINT -> DELIVER -> RETURN -> COMPLETE
Monitors /robot/status and coordinates /robot/set_mode and /robot/delivery_task.

Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
"""

import threading
import time
import rclpy
from rclpy.executors import ExternalShutdownException, MultiThreadedExecutor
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
        self._last_task_aborted_by_estop = False
        self.mission_started = False
        self._mission_thread = None
        self.get_logger().info("[MISSION] Mission Manager ready. Waiting for robot telemetry...")

        if self.auto_start:
            self.timer = self.create_timer(1.0, self._check_start_mission, callback_group=self.cb_group)

    def _status_callback(self, msg: RobotStatus):
        self.last_status = msg

    def _check_start_mission(self):
        if self.mission_started or self.last_status is None:
            return
        self.mission_started = True
        self.timer.cancel()
        self._mission_thread = threading.Thread(target=self._run_mission_sequence, daemon=True)
        self._mission_thread.start()

    def _wait_future(self, future, timeout_sec: float):
        done = threading.Event()
        future.add_done_callback(lambda _: done.set())
        if not done.wait(timeout=timeout_sec):
            return None
        try:
            return future.result()
        except Exception:
            return None

    def _wait_for_resume_if_estop(self) -> bool:
        if not self._last_task_aborted_by_estop and (
            self.last_status is None or not self.last_status.emergency_stop
        ):
            return False
        self.get_logger().warn("[MISSION] Interrupted by Emergency Stop. Waiting for RESET + RESUME (mode=RUNNING)...")
        while rclpy.ok():
            status = self.last_status
            if status is not None and not status.emergency_stop and status.mode == 'RUNNING':
                self.get_logger().info("[MISSION] Emergency Stop cleared and RUNNING received. Resuming mission...")
                return True
            time.sleep(0.25)
        return False

    def _run_mission_sequence(self):
        self.get_logger().info("[MISSION] Starting delivery")

        # 1. Set mode to RUNNING
        if not self._set_robot_mode('RUNNING'):
            self.get_logger().error("[MISSION] Failed to set RUNNING mode. Aborting mission.")
            return

        # 2. Command robot: MOVE TO DELIVERY POINT (retrying if resumed after E-Stop)
        while rclpy.ok():
            self.get_logger().info("[MISSION] Dispatching movement to customer delivery point...")
            if self._execute_task_blocking("MOVE_TO_DELIVERY_POINT", 5.0):
                break
            if not self._wait_for_resume_if_estop():
                self.get_logger().error("[MISSION] Delivery movement failed or was cancelled.")
                return
        if not rclpy.ok():
            return

        # 3. Simulate package drop-off (DELIVER)
        self._set_robot_mode('DELIVERING')
        self.get_logger().info("[MISSION] Delivery complete")
        time.sleep(1.0)
        if not rclpy.ok():
            return

        # 4. Command robot: RETURN TO BASE (retrying if resumed after E-Stop)
        self._set_robot_mode('RUNNING')
        while rclpy.ok():
            self.get_logger().info("[MISSION] Returning to base")
            if self._execute_task_blocking("RETURN_TO_BASE", 5.0):
                break
            if not self._wait_for_resume_if_estop():
                self.get_logger().error("[MISSION] Return leg failed or was cancelled.")
                return
        if not rclpy.ok():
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
        res = self._wait_future(self.cli_mode.call_async(req), timeout_sec=5.0)
        return res.success if res is not None else False

    def _execute_task_blocking(self, task_name: str, duration: float) -> bool:
        self._last_task_aborted_by_estop = False
        if not self.action_client.wait_for_server(timeout_sec=5.0):
            return False

        goal = ExecuteTask.Goal()
        goal.task_name = task_name
        goal.duration = duration

        goal_handle = self._wait_future(self.action_client.send_goal_async(goal), timeout_sec=5.0)
        if goal_handle is None or not goal_handle.accepted:
            self._last_task_aborted_by_estop = bool(
                self.last_status is not None and self.last_status.emergency_stop
            )
            return False

        result = self._wait_future(goal_handle.get_result_async(), timeout_sec=duration + 10.0)
        if result is None:
            return False
        if not result.result.success and "emergency stop" in result.result.message.lower():
            self._last_task_aborted_by_estop = True
        return bool(result.result.success)


def main(args=None):
    rclpy.init(args=args)
    node = MissionManagerNode()
    executor = MultiThreadedExecutor()
    executor.add_node(node)
    try:
        executor.spin()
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
