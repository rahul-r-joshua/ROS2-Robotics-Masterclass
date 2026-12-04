"""
Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
"""

from launch import LaunchDescription
from launch.actions import GroupAction
from launch_ros.actions import PushRosNamespace, Node


def generate_launch_description():
    """Demonstrates launching two isolated robot instances using namespaces."""
    return LaunchDescription([
        # Robot Alpha Namespace
        GroupAction(
            actions=[
                PushRosNamespace('robot_alpha'),
                Node(
                    package='ros2_learning_launch',
                    executable='sensor_publisher',
                    name='sensor_pub',
                    output='screen'
                ),
                Node(
                    package='ros2_learning_launch',
                    executable='data_processor',
                    name='data_proc',
                    output='screen'
                ),
                Node(
                    package='ros2_learning_launch',
                    executable='system_monitor',
                    name='sys_mon',
                    output='screen'
                ),
            ]
        ),
        # Robot Beta Namespace
        GroupAction(
            actions=[
                PushRosNamespace('robot_beta'),
                Node(
                    package='ros2_learning_launch',
                    executable='sensor_publisher',
                    name='sensor_pub',
                    output='screen'
                ),
                Node(
                    package='ros2_learning_launch',
                    executable='data_processor',
                    name='data_proc',
                    output='screen'
                ),
                Node(
                    package='ros2_learning_launch',
                    executable='system_monitor',
                    name='sys_mon',
                    output='screen'
                ),
            ]
        ),
    ])
