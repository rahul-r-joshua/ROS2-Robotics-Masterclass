#!/usr/bin/env python3
"""
Lesson 03: Robot Mode Service Server with State Machine
Manages robot operating states: IDLE, RUNNING, PAUSED, STOPPED.
Uses standard ROS 2 services:
- SetBool on '/robot/set_run_mode' (True = START/RUN, False = STOP)
- Trigger on '/robot/pause_mode' (PAUSE transition)
- Trigger on '/robot/resume_mode' (RESUME transition)
- Trigger on '/robot/reset_mode' (RESET to IDLE)

Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
"""

import rclpy
from rclpy.executors import ExternalShutdownException
from rclpy.node import Node
from example_interfaces.srv import SetBool, Trigger


class RobotModeServer(Node):
    def __init__(self):
        super().__init__('robot_mode_service')

        # State machine states: IDLE, RUNNING, PAUSED, STOPPED
        self.current_state = 'IDLE'

        # Service for START (True) and STOP (False)
        self.set_mode_srv = self.create_service(
            SetBool,
            '/robot/set_run_mode',
            self._handle_set_run_mode
        )
        # Convenience alias for /robot/set_mode
        self.set_mode_alias_srv = self.create_service(
            SetBool,
            '/robot/set_mode',
            self._handle_set_run_mode
        )

        # Service for PAUSE
        self.pause_srv = self.create_service(
            Trigger,
            '/robot/pause_mode',
            self._handle_pause_mode
        )

        # Service for RESUME
        self.resume_srv = self.create_service(
            Trigger,
            '/robot/resume_mode',
            self._handle_resume_mode
        )

        # Service for RESET
        self.reset_srv = self.create_service(
            Trigger,
            '/robot/reset_mode',
            self._handle_reset_mode
        )

        self.get_logger().info(f"RobotModeServer initialized. Current state: [{self.current_state}]")
        self.get_logger().info("Services available: /robot/set_run_mode, /robot/pause_mode, /robot/resume_mode, /robot/reset_mode")

    def _handle_set_run_mode(self, request: SetBool.Request, response: SetBool.Response):
        desired_active = request.data

        if desired_active:  # Command: START
            if self.current_state in ('IDLE', 'PAUSED'):
                self.current_state = 'RUNNING'
                response.success = True
                response.message = f"Transition successful. State is now [{self.current_state}]."
                self.get_logger().info(response.message)
            elif self.current_state == 'RUNNING':
                response.success = False
                response.message = "Robot is already in [RUNNING] state."
                self.get_logger().warn(response.message)
            else:  # STOPPED
                response.success = False
                response.message = "Cannot transition directly from [STOPPED] to [RUNNING]. Must RESET first."
                self.get_logger().error(response.message)
        else:  # Command: STOP
            if self.current_state in ('RUNNING', 'PAUSED'):
                self.current_state = 'STOPPED'
                response.success = True
                response.message = f"Robot brought to immediate stop. State is now [{self.current_state}]."
                self.get_logger().info(response.message)
            elif self.current_state == 'STOPPED':
                response.success = False
                response.message = "Robot is already in [STOPPED] state."
                self.get_logger().warn(response.message)
            else:  # IDLE
                self.current_state = 'STOPPED'
                response.success = True
                response.message = f"Robot stopped from IDLE. State is now [{self.current_state}]."
                self.get_logger().info(response.message)

        return response

    def _handle_pause_mode(self, request: Trigger.Request, response: Trigger.Response):
        if self.current_state == 'RUNNING':
            self.current_state = 'PAUSED'
            response.success = True
            response.message = "Robot mission PAUSED."
            self.get_logger().info(response.message)
        elif self.current_state == 'PAUSED':
            response.success = False
            response.message = "Robot is already in [PAUSED] state. Use RESUME or START to continue."
            self.get_logger().warn(response.message)
        else:
            response.success = False
            response.message = f"Cannot PAUSE while in [{self.current_state}] state. Robot must be [RUNNING]."
            self.get_logger().warn(response.message)
        return response

    def _handle_resume_mode(self, request: Trigger.Request, response: Trigger.Response):
        if self.current_state == 'PAUSED':
            self.current_state = 'RUNNING'
            response.success = True
            response.message = f"Transition successful. State is now [{self.current_state}]."
            self.get_logger().info(response.message)
        elif self.current_state == 'RUNNING':
            response.success = False
            response.message = "Robot is already in [RUNNING] state."
            self.get_logger().warn(response.message)
        else:
            response.success = False
            response.message = f"Cannot RESUME from [{self.current_state}]. Robot must be in [PAUSED] state."
            self.get_logger().error(response.message)
        return response

    def _handle_reset_mode(self, request: Trigger.Request, response: Trigger.Response):
        if self.current_state == 'RUNNING':
            response.success = False
            response.message = "Safety violation: Cannot RESET while robot is actively RUNNING! Stop first."
            self.get_logger().error(response.message)
        else:
            self.current_state = 'IDLE'
            response.success = True
            response.message = "Robot state machine RESET to [IDLE]."
            self.get_logger().info(response.message)
        return response


def main(args=None):
    rclpy.init(args=args)
    node = RobotModeServer()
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
