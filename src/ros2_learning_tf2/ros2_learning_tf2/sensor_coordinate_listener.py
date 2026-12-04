#!/usr/bin/env python3
"""
Lesson 07: Sensor Coordinate Listener
Listens to the TF2 tree and transforms a point measured in 'laser_sensor' coordinates
into 'robot_base' coordinates and 'world' coordinates.

Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
"""

import rclpy
from rclpy.duration import Duration
from rclpy.executors import ExternalShutdownException
from rclpy.node import Node
from tf2_ros import TransformException
from tf2_ros.buffer import Buffer
from tf2_ros.transform_listener import TransformListener


class SensorCoordinateListener(Node):
    def __init__(self):
        super().__init__('sensor_coordinate_listener')
        self.tf_buffer = Buffer()
        self.tf_listener = TransformListener(self.tf_buffer, self)

        # Query transform every 1.0 second
        self.timer = self.create_timer(1.0, self._lookup_and_transform)
        self.get_logger().info("SensorCoordinateListener ready. Listening for 'world' <-> 'laser_sensor' transforms...")

    def _lookup_and_transform(self):
        # Simulated obstacle detected 1.50 meters directly in front of the laser sensor
        obstacle_in_laser_x = 1.50
        obstacle_in_laser_y = 0.0

        try:
            # 1. Lookup transform from 'world' to 'laser_sensor'
            tf_world_to_laser = self.tf_buffer.lookup_transform(
                'world',
                'laser_sensor',
                rclpy.time.Time(),
                timeout=Duration(seconds=0.2)
            )

            # Extract translation of laser relative to world
            laser_world_x = tf_world_to_laser.transform.translation.x
            laser_world_y = tf_world_to_laser.transform.translation.y

            # 2. Lookup transform from 'robot_base' to 'laser_sensor'
            tf_base_to_laser = self.tf_buffer.lookup_transform(
                'robot_base',
                'laser_sensor',
                rclpy.time.Time(),
                timeout=Duration(seconds=0.2)
            )
            laser_base_x = tf_base_to_laser.transform.translation.x

            # Compute obstacle position in robot_base frame
            obstacle_base_x = obstacle_in_laser_x + laser_base_x

            self.get_logger().info(
                f"[COORDINATE RESOLUTION]\n"
                f"  * Detected Obstacle in 'laser_sensor' frame : (x={obstacle_in_laser_x:.2f} m, y={obstacle_in_laser_y:.2f} m)\n"
                f"  * Obstacle in 'robot_base' frame            : (x={obstacle_base_x:.2f} m)\n"
                f"  * Laser Sensor origin in 'world' frame     : (x={laser_world_x:.2f} m, y={laser_world_y:.2f} m)\n"
                f"  -------------------------------------------------------"
            )

        except TransformException as ex:
            self.get_logger().warn(f"Transform lookup waiting: {ex}")


def main(args=None):
    rclpy.init(args=args)
    node = SensorCoordinateListener()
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
