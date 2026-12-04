#!/usr/bin/env python3
"""
Lesson 05: Configurable Robot Node
Demonstrates declaring parameters, descriptors, reading runtime parameters,
dynamic reconfiguration callbacks, and parameter change event handling.

Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
"""

import rclpy
from rclpy.executors import ExternalShutdownException
from rclpy.node import Node
from rcl_interfaces.msg import ParameterDescriptor, SetParametersResult, ParameterType


class ConfigurableRobotNode(Node):
    def __init__(self):
        super().__init__('configurable_robot_node')

        # 1. Parameter Descriptors for CLI introspection
        name_desc = ParameterDescriptor(
            type=ParameterType.PARAMETER_STRING,
            description="Human-readable identifier for the robot unit."
        )
        speed_desc = ParameterDescriptor(
            type=ParameterType.PARAMETER_DOUBLE,
            description="Maximum linear velocity limit in meters/second (0.1 to 3.0)."
        )
        rate_desc = ParameterDescriptor(
            type=ParameterType.PARAMETER_DOUBLE,
            description="Control update frequency in Hertz (0.5 to 20.0)."
        )
        enabled_desc = ParameterDescriptor(
            type=ParameterType.PARAMETER_BOOL,
            description="Master enable switch for robot operations."
        )

        # 2. Declare parameters with default values and descriptions
        self.declare_parameter('robot_name', 'apollo_rover', name_desc)
        self.declare_parameter('max_speed', 1.0, speed_desc)
        self.declare_parameter('update_rate', 2.0, rate_desc)
        self.declare_parameter('enabled', True, enabled_desc)

        # 3. Read active values into member variables
        self.robot_name = self.get_parameter('robot_name').get_parameter_value().string_value
        self.max_speed = self.get_parameter('max_speed').get_parameter_value().double_value
        self.update_rate = self.get_parameter('update_rate').get_parameter_value().double_value
        if self.update_rate < 0.5 or self.update_rate > 20.0:
            self.get_logger().warn(
                f"Initial update_rate {self.update_rate} out of bounds [0.5, 20.0]; falling back to 2.0 Hz."
            )
            self.update_rate = 2.0
        self.enabled = self.get_parameter('enabled').get_parameter_value().bool_value

        # 4. Register dynamic parameter validation callback
        self.add_on_set_parameters_callback(self._on_parameters_changed)

        # 5. Create loop timer based on update_rate
        self.timer = self.create_timer(1.0 / self.update_rate, self._loop_callback)

        self.get_logger().info("==================================================")
        self.get_logger().info("Configurable Robot Node started with parameters:")
        self.get_logger().info(f"  * robot_name  : {self.robot_name}")
        self.get_logger().info(f"  * max_speed   : {self.max_speed:.2f} m/s")
        self.get_logger().info(f"  * update_rate : {self.update_rate:.1f} Hz")
        self.get_logger().info(f"  * enabled     : {self.enabled}")
        self.get_logger().info("==================================================")

    def _loop_callback(self):
        if not self.enabled:
            self.get_logger().warn(f"[{self.robot_name}] Robot is currently DISABLED (enabled=False).")
            return

        self.get_logger().info(
            f"[{self.robot_name}] Operating nominal: Max speed limit = {self.max_speed:.2f} m/s "
            f"@ {self.update_rate:.1f} Hz"
        )

    def _on_parameters_changed(self, params):
        """Validate all parameters first, then apply atomically."""
        result = SetParametersResult()
        result.successful = True

        new_max_speed = None
        new_update_rate = None
        new_enabled = None
        new_robot_name = None

        for param in params:
            if param.name == 'max_speed':
                val = param.value
                if val < 0.1 or val > 3.0:
                    result.successful = False
                    result.reason = f"max_speed must be between 0.1 and 3.0 m/s (received {val})"
                    self.get_logger().error(result.reason)
                    return result
                new_max_speed = val
            elif param.name == 'update_rate':
                val = param.value
                if val < 0.5 or val > 20.0:
                    result.successful = False
                    result.reason = f"update_rate must be between 0.5 and 20.0 Hz (received {val})"
                    self.get_logger().error(result.reason)
                    return result
                new_update_rate = val
            elif param.name == 'enabled':
                new_enabled = param.value
            elif param.name == 'robot_name':
                new_robot_name = param.value

        if new_max_speed is not None:
            self.max_speed = new_max_speed
            self.get_logger().info(f"Dynamically updated max_speed to {self.max_speed:.2f} m/s")
        if new_update_rate is not None:
            self.update_rate = new_update_rate
            self.timer.cancel()
            self.timer = self.create_timer(1.0 / self.update_rate, self._loop_callback)
            self.get_logger().info(f"Dynamically adjusted update_rate to {self.update_rate:.1f} Hz")
        if new_enabled is not None:
            self.enabled = new_enabled
            state_str = "ENABLED" if self.enabled else "DISABLED"
            self.get_logger().warn(f"Robot master state switched to {state_str}")
        if new_robot_name is not None:
            self.robot_name = new_robot_name
            self.get_logger().info(f"Robot renamed to '{self.robot_name}'")

        return result


def main(args=None):
    rclpy.init(args=args)
    node = ConfigurableRobotNode()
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
