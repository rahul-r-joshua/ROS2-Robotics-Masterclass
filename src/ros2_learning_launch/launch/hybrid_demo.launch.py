"""
Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
"""

import os
from launch import LaunchDescription
from launch_ros.actions import Node


def generate_launch_description():
    """Launch a hybrid Python and C++ data pipeline."""
    return LaunchDescription([
        # Python sensor publisher
        Node(
            package='ros2_learning_launch',
            executable='sensor_publisher_py',
            name='sensor_publisher',
            parameters=[{'sensor_name': 'hybrid_sonar', 'publish_rate': 2.0}],
            output='screen'
        ),
        # C++ data processor
        Node(
            package='ros2_learning_launch',
            executable='data_processor_cpp',
            name='data_processor',
            output='screen'
        ),
        # C++ system monitor
        Node(
            package='ros2_learning_launch',
            executable='system_monitor_cpp',
            name='system_monitor',
            output='screen'
        ),
    ])
