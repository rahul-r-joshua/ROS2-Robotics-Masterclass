#!/usr/bin/env python3
"""
Solution to Lesson 05 Challenge:
Strict Limits Robot Node with Emergency Stop interlock parameter.

Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
"""

import rclpy
from rclpy.executors import ExternalShutdownException
from rclpy.node import Node
from rcl_interfaces.msg import SetParametersResult


class StrictLimitsRobotNode(Node):
    def __init__(self):
        super().__init__('strict_limits_robot_node')

        # Declare parameters
        self.declare_parameter('robot_name', 'sentinel_rover')
        self.declare_parameter('max_speed', 1.0)
        self.declare_parameter('enabled', True)
        self.declare_parameter('emergency_stop_triggered', False)

        self.robot_name = self.get_parameter('robot_name').value
        self.max_speed = self.get_parameter('max_speed').value
        self.enabled = self.get_parameter('enabled').value
        self.e_stop = self.get_parameter('emergency_stop_triggered').value

        self.add_on_set_parameters_callback(self._validate_params)
        self.timer = self.create_timer(1.0, self._tick)

        self.get_logger().info(f"StrictLimitsRobotNode running: {self.robot_name}, E-Stop: {self.e_stop}")

    def _tick(self):
        if self.e_stop:
            self.get_logger().error(f"[{self.robot_name}] HARD EMERGENCY STOP ACTIVE! Movement locked.")
        elif not self.enabled:
            self.get_logger().warn(f"[{self.robot_name}] System disabled.")
        else:
            self.get_logger().info(f"[{self.robot_name}] System nominal. Speed limit: {self.max_speed:.1f} m/s")

    def _validate_params(self, params):
        result = SetParametersResult(successful=True)
        next_e_stop = self.e_stop
        next_max_speed = self.max_speed
        next_enabled = self.enabled
        next_robot_name = self.robot_name

        for p in params:
            if p.name == 'emergency_stop_triggered':
                next_e_stop = p.value
            elif p.name == 'enabled':
                next_enabled = p.value
            elif p.name == 'robot_name':
                next_robot_name = p.value
            elif p.name == 'max_speed':
                if p.value < 0.0 or p.value > 2.0:
                    result.successful = False
                    result.reason = "Strict limit exceeded: speed must be between 0.0 and 2.0 m/s."
                    return result
                next_max_speed = p.value

        if next_e_stop and next_max_speed > 0.0:
            # Triggering E-Stop forces speed to 0; reject explicit speed increases while E-Stop stays active
            if any(p.name == 'max_speed' for p in params):
                result.successful = False
                result.reason = "Cannot increase speed while Emergency Stop is active!"
                return result
        if next_e_stop and next_enabled and any(p.name == 'enabled' for p in params):
            result.successful = False
            result.reason = "Cannot enable robot while Emergency Stop is active!"
            return result

        self.e_stop = next_e_stop
        self.robot_name = next_robot_name
        if self.e_stop:
            self.enabled = False
            self.max_speed = 0.0
            self.get_logger().error("EMERGENCY STOP TRIGGERED! Disabling robot immediately.")
        else:
            self.enabled = next_enabled
            self.max_speed = next_max_speed
        return result


def main(args=None):
    rclpy.init(args=args)
    node = StrictLimitsRobotNode()
    try:
        rclpy.spin(node)
    except (KeyboardInterrupt, ExternalShutdownException):
        pass
    finally:
        node.destroy_node()
        if rclpy.ok():
            rclpy.shutdown()


if __name__ == '__main__':
    main()
