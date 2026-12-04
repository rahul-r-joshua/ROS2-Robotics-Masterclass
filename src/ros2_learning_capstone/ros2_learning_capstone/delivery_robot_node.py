#!/usr/bin/env python3
"""
Lesson 10 Capstone: Virtual Delivery Robot
Simulates an autonomous delivery robot:
- Action Server: /robot/delivery_task (ExecuteTask.action)
- Service Server: /robot/set_mode (SetRobotMode.srv)
- Topic Publisher: /robot/status (RobotStatus.msg @ 2 Hz)
- Dynamic TF2 Broadcaster: 'world' -> '<robot_name>'
- Dynamic parameters: robot_name, movement_speed, battery_drain_rate

Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
"""

import threading
import time
import rclpy
from rclpy.executors import MultiThreadedExecutor, ExternalShutdownException
from rclpy.node import Node
from rclpy.action import ActionServer, CancelResponse, GoalResponse
from rclpy.callback_groups import ReentrantCallbackGroup
from rclpy.qos import QoSProfile, QoSDurabilityPolicy, QoSReliabilityPolicy
from geometry_msgs.msg import TransformStamped
from tf2_ros import TransformBroadcaster
from ros2_learning_interfaces.msg import RobotStatus
from ros2_learning_interfaces.srv import SetRobotMode
from ros2_learning_interfaces.action import ExecuteTask


class DeliveryRobotNode(Node):
    def __init__(self):
        super().__init__('delivery_robot_node')

        # 1. Declare configurable parameters
        self.declare_parameter('robot_name', 'delivery_bot_01')
        self.declare_parameter('movement_speed', 1.0)
        self.declare_parameter('battery_drain_rate', 0.2)

        self.robot_name = self.get_parameter('robot_name').value
        self.movement_speed = float(self.get_parameter('movement_speed').value)
        if self.movement_speed <= 0.0:
            self.get_logger().warn(f"Invalid movement_speed ({self.movement_speed}); falling back to 1.0.")
            self.movement_speed = 1.0
        self.battery_drain_rate = float(self.get_parameter('battery_drain_rate').value)

        # Robot internal state (synchronized across MultiThreadedExecutor callbacks)
        self._state_lock = threading.Lock()
        self.current_mode = 'IDLE'
        self.battery = 100.0
        self.emergency_stop = False
        self.current_x = 0.0

        # 2. Topic Publisher: RobotStatus (Transient Local QoS for late joiners)
        status_qos = QoSProfile(
            depth=1,
            durability=QoSDurabilityPolicy.TRANSIENT_LOCAL,
            reliability=QoSReliabilityPolicy.RELIABLE
        )
        self.status_pub = self.create_publisher(RobotStatus, '/robot/status', status_qos)
        self.status_timer = self.create_timer(0.5, self._publish_status)  # 2 Hz

        # 3. Service Server: SetRobotMode
        self.mode_srv = self.create_service(
            SetRobotMode,
            '/robot/set_mode',
            self._handle_mode_request,
            callback_group=ReentrantCallbackGroup()
        )

        # 4. Action Server: ExecuteTask
        self.action_server = ActionServer(
            self,
            ExecuteTask,
            '/robot/delivery_task',
            execute_callback=self._execute_task_callback,
            goal_callback=self._goal_callback,
            cancel_callback=self._cancel_callback,
            callback_group=ReentrantCallbackGroup()
        )

        # 5. TF2 Broadcaster
        self.tf_broadcaster = TransformBroadcaster(self)

        self.get_logger().info(f"[ROBOT] Delivery Robot '{self.robot_name}' online in mode [{self.current_mode}].")

    def _publish_status(self, drain_battery: bool = True):
        with self._state_lock:
            if drain_battery and not self.emergency_stop and self.battery > 0.0:
                self.battery = max(0.0, self.battery - (self.battery_drain_rate * 0.5))

            msg = RobotStatus()
            msg.robot_name = self.robot_name
            msg.battery_percentage = round(self.battery, 1)
            msg.mode = self.current_mode
            msg.emergency_stop = self.emergency_stop
            x_val = round(self.current_x, 3)

        self.status_pub.publish(msg)

        # Broadcast TF2 transform 'world' -> robot frame
        t = TransformStamped()
        t.header.stamp = self.get_clock().now().to_msg()
        t.header.frame_id = 'world'
        t.child_frame_id = self.robot_name
        t.transform.translation.x = x_val
        t.transform.translation.y = 0.0
        t.transform.translation.z = 0.0
        t.transform.rotation.w = 1.0
        self.tf_broadcaster.sendTransform(t)

    def _handle_mode_request(self, req, resp):
        mode = req.mode.upper().strip()
        publish_now = False
        with self._state_lock:
            if mode == 'EMERGENCY_STOP':
                self.emergency_stop = True
                self.current_mode = 'EMERGENCY_STOP'
                resp.success = True
                resp.message = "EMERGENCY STOP TRIGGERED! All motion disabled."
                self.get_logger().error(f"[ROBOT] {resp.message}")
                publish_now = True
            elif mode == 'RESET':
                self.emergency_stop = False
                self.current_mode = 'IDLE'
                resp.success = True
                resp.message = "System reset to IDLE."
                self.get_logger().info(f"[ROBOT] {resp.message}")
                publish_now = True
            elif self.emergency_stop:
                resp.success = False
                resp.message = "Cannot change mode while EMERGENCY STOP is engaged. Send RESET first."
                self.get_logger().warn(f"[ROBOT] {resp.message}")
            elif mode in ('IDLE', 'RUNNING', 'DELIVERING', 'RESUME'):
                self.current_mode = 'RUNNING' if mode == 'RESUME' else mode
                resp.success = True
                resp.message = f"Mode set to [{self.current_mode}]."
                self.get_logger().info(f"[ROBOT] {resp.message}")
                publish_now = True
            else:
                resp.success = False
                resp.message = f"Unsupported mode: {mode}"
                self.get_logger().warn(f"[ROBOT] {resp.message}")

        if publish_now:
            self._publish_status(drain_battery=False)
        return resp

    def _goal_callback(self, goal_request):
        with self._state_lock:
            estop = self.emergency_stop
        if estop:
            self.get_logger().error("[ROBOT] Rejected goal: Emergency Stop is active!")
            return GoalResponse.REJECT
        if goal_request.duration <= 0.0:
            return GoalResponse.REJECT
        return GoalResponse.ACCEPT

    def _cancel_callback(self, goal_handle):
        self.get_logger().warn("[ROBOT] Received mission cancellation request.")
        return CancelResponse.ACCEPT

    def _execute_task_callback(self, goal_handle):
        task_name = goal_handle.request.task_name
        duration = goal_handle.request.duration / self.movement_speed
        feedback = ExecuteTask.Feedback()
        result = ExecuteTask.Result()

        direction = 1.0 if "DELIVERY" in task_name.upper() else -1.0
        with self._state_lock:
            start_x = self.current_x
        target_x = 5.0 if direction > 0 else 0.0

        if direction > 0:
            self.get_logger().info("[ROBOT] Moving to delivery point")
        else:
            self.get_logger().info("[ROBOT] Returning to base dock")

        elapsed = 0.0
        step_dt = 0.25

        while elapsed < duration and rclpy.ok():
            # Check for cancellation or emergency stop
            with self._state_lock:
                estop = self.emergency_stop
            if goal_handle.is_cancel_requested:
                goal_handle.canceled()
                result.success = False
                result.message = "Mission task canceled by client."
                self.get_logger().warn(f"[ROBOT] {result.message}")
                return result
            elif estop:
                goal_handle.abort()
                result.success = False
                result.message = "Mission task aborted due to Emergency Stop."
                self.get_logger().warn(f"[ROBOT] {result.message}")
                return result

            time.sleep(step_dt)
            elapsed = min(elapsed + step_dt, duration)
            progress_ratio = elapsed / duration
            with self._state_lock:
                self.current_x = start_x + (target_x - start_x) * progress_ratio

            pct = round(progress_ratio * 100.0)
            feedback.progress = float(pct)
            goal_handle.publish_feedback(feedback)

            # Log clean milestones (20%, 40%, 60%, 80%, 100%)
            if pct % 20 == 0 or pct == 100:
                self.get_logger().info(f"[ROBOT] Progress: {pct}%")

        with self._state_lock:
            estop = self.emergency_stop
        if goal_handle.is_cancel_requested:
            goal_handle.canceled()
            result.success = False
            result.message = "Mission task canceled by client."
            self.get_logger().warn(f"[ROBOT] {result.message}")
            return result
        if estop:
            goal_handle.abort()
            result.success = False
            result.message = "Mission task aborted due to Emergency Stop."
            self.get_logger().warn(f"[ROBOT] {result.message}")
            return result

        goal_handle.succeed()
        result.success = True
        result.message = f"Task '{task_name}' finished successfully."
        return result


def main(args=None):
    rclpy.init(args=args)
    node = DeliveryRobotNode()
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
