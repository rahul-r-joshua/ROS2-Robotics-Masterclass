#!/usr/bin/env python3
"""
Solution to Lesson 02 Challenge:
Command Velocity Multiplexer Node (Python).
Switches between autonomous navigation (/robot/nav_cmd_vel) and manual teleoperation
(/robot/teleop_cmd_vel) based on the /robot/enable_autonomous flag, routing commands
to /robot/cmd_vel.

Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
"""

import rclpy
from rclpy.executors import ExternalShutdownException
from rclpy.node import Node
from geometry_msgs.msg import Twist
from std_msgs.msg import Bool


class CmdVelMultiplexer(Node):
    def __init__(self):
        super().__init__('cmd_vel_multiplexer')

        self.autonomous_enabled = True

        # Publisher for routed velocity commands
        self.pub_cmd_vel = self.create_publisher(Twist, '/robot/cmd_vel', 10)

        # Subscribers
        self.sub_nav = self.create_subscription(
            Twist,
            '/robot/nav_cmd_vel',
            self._nav_callback,
            10
        )
        self.sub_teleop = self.create_subscription(
            Twist,
            '/robot/teleop_cmd_vel',
            self._teleop_callback,
            10
        )
        self.sub_select = self.create_subscription(
            Bool,
            '/robot/enable_autonomous',
            self._select_callback,
            10
        )

        self.get_logger().info('CmdVelMultiplexer (Python) active. Routing commands to /robot/cmd_vel.')

    def _nav_callback(self, msg: Twist):
        if self.autonomous_enabled:
            self.pub_cmd_vel.publish(msg)
            self.get_logger().info('[MUX ROUTE: AUTO] Passing autonomous navigation command')

    def _teleop_callback(self, msg: Twist):
        if not self.autonomous_enabled:
            self.pub_cmd_vel.publish(msg)
            self.get_logger().info('[MUX ROUTE: TELEOP] Passing manual teleoperation command')

    def _select_callback(self, msg: Bool):
        self.autonomous_enabled = msg.data
        mode_str = 'ENABLED (AUTO PRIORITY)' if self.autonomous_enabled else 'DISABLED (TELEOP PRIORITY)'
        self.get_logger().info(f'[MUX SWITCH] Autonomous Mode is now: {mode_str}')


def main(args=None):
    rclpy.init(args=args)
    node = CmdVelMultiplexer()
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
