#!/usr/bin/env python3
"""
Solution to Lesson 05 Challenge:
Strict Limits Robot Node with Emergency Stop interlock parameter.
"""

import rclpy
from rclpy.node import Node
from rcl_interfaces.msg import ParameterDescriptor, SetParametersResult, ParameterType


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
        for p in params:
            if p.name == 'emergency_stop_triggered':
                self.e_stop = p.value
                if self.e_stop:
                    self.enabled = False
                    self.max_speed = 0.0
                    self.get_logger().error("EMERGENCY STOP TRIGGERED! Disabling robot immediately.")
            elif p.name == 'max_speed':
                if self.e_stop and p.value > 0.0:
                    result.successful = False
                    result.reason = "Cannot increase speed while Emergency Stop is active!"
                    return result
                if p.value < 0.0 or p.value > 2.0:
                    result.successful = False
                    result.reason = "Strict limit exceeded: speed must be between 0.0 and 2.0 m/s."
                    return result
                self.max_speed = p.value
        return result


def main(args=None):
    rclpy.init(args=args)
    node = StrictLimitsRobotNode()
    try:
        rclpy.spin(node)
    except KeyboardInterrupt:
        pass
    finally:
        node.destroy_node()
        if rclpy.ok():
            rclpy.shutdown()


if __name__ == '__main__':
    main()
