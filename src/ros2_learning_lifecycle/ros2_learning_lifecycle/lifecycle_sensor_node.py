#!/usr/bin/env python3
"""
Lesson 09: Lifecycle Sensor Node
Implements a managed sensor node using rclpy.lifecycle.LifecycleNode.
Demonstrates transitions between:
- unconfigured
- inactive
- active
- finalized
The node ONLY transmits sensor data when in the ACTIVE state.

Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
"""

import rclpy
from rclpy.executors import ExternalShutdownException
from rclpy.lifecycle import LifecycleNode, LifecycleState, TransitionCallbackReturn
from std_msgs.msg import String


class LifecycleSensorNode(LifecycleNode):
    def __init__(self):
        super().__init__('lifecycle_sensor_node')
        self.pub = None
        self.timer = None
        self.reading_count = 0
        self.get_logger().info("LifecycleSensorNode constructed. Current State: [UNCONFIGURED]")

    def on_configure(self, state: LifecycleState) -> TransitionCallbackReturn:
        """Allocate resources, publishers, and parameters."""
        self.get_logger().info(f"on_configure() callback called from state: [{state.label}]")
        
        # Create lifecycle publisher (inactive by default)
        self.pub = self.create_lifecycle_publisher(String, 'lifecycle_sensor/readings', 10)
        
        # Create timer (fires every 1.0s, but only publishes if active)
        self.timer = self.create_timer(1.0, self._timer_callback)
        
        self.get_logger().info("Configuration complete. Transitioning to [INACTIVE].")
        return TransitionCallbackReturn.SUCCESS

    def on_activate(self, state: LifecycleState) -> TransitionCallbackReturn:
        """Activate publishers and begin active hardware execution."""
        self.get_logger().info(f"on_activate() callback called from state: [{state.label}]")
        self.get_logger().info("Starting sensor data acquisition! State is now [ACTIVE].")
        return super().on_activate(state)

    def on_deactivate(self, state: LifecycleState) -> TransitionCallbackReturn:
        """Pause execution and silence publishers."""
        self.get_logger().info(f"on_deactivate() callback called from state: [{state.label}]")
        self.get_logger().info("Stopping sensor data transmission. State is now [INACTIVE].")
        return super().on_deactivate(state)

    def on_cleanup(self, state: LifecycleState) -> TransitionCallbackReturn:
        """Release allocated resources, destroying publishers and timers."""
        self.get_logger().info(f"on_cleanup() callback called from state: [{state.label}]")
        if self.timer:
            self.destroy_timer(self.timer)
            self.timer = None
        if self.pub:
            self.destroy_lifecycle_publisher(self.pub)
            self.pub = None
        self.get_logger().info("Cleanup complete. Node reset to [UNCONFIGURED].")
        return TransitionCallbackReturn.SUCCESS

    def on_shutdown(self, state: LifecycleState) -> TransitionCallbackReturn:
        """Final shutdown handler."""
        self.get_logger().info(f"on_shutdown() callback called from state: [{state.label}]. Finalizing.")
        if self.timer:
            self.destroy_timer(self.timer)
            self.timer = None
        if self.pub:
            self.destroy_lifecycle_publisher(self.pub)
            self.pub = None
        return super().on_shutdown(state)

    def _timer_callback(self):
        # In ROS 2 Lifecycle, LifecyclePublisher automatically silences messages if not active,
        # but we also explicitly check is_activated for clear educational visibility.
        if self.pub is not None and self.pub.is_activated:
            self.reading_count += 1
            msg = String()
            msg.data = f"Sensor Laser Scan Data #{self.reading_count} - Range: 2.85m"
            self.pub.publish(msg)
            self.get_logger().info(f"[ACTIVE PUBLISH] {msg.data}")
        else:
            self.get_logger().debug("Timer ticked, but publisher is INACTIVE. Suppressing output.")


def main(args=None):
    rclpy.init(args=args)
    node = LifecycleSensorNode()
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
