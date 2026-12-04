"""
Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
"""

from launch import LaunchDescription
from launch_ros.actions import Node


def generate_launch_description():
    return LaunchDescription([
        Node(
            package='ros2_learning_tf2',
            executable='static_frame_broadcaster',
            name='static_broadcaster',
            output='screen'
        ),
        Node(
            package='ros2_learning_tf2',
            executable='dynamic_frame_broadcaster',
            name='dynamic_broadcaster',
            output='screen'
        ),
        Node(
            package='ros2_learning_tf2',
            executable='sensor_coordinate_listener',
            name='coord_listener',
            output='screen'
        ),
    ])
