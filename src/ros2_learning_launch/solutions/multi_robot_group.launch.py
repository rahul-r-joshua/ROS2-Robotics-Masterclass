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
    """
    Solution to Lesson 06 Challenge:
    Launches a multi-agent fleet (drone_1, drone_2, drone_3) with distinct namespaces
    and independent sensor frequencies.
    """
    fleet = [
        ('drone_1', 1.0),
        ('drone_2', 3.0),
        ('drone_3', 5.0)
    ]

    actions = []
    for drone_name, rate in fleet:
        group = GroupAction(
            actions=[
                PushRosNamespace(drone_name),
                Node(
                    package='ros2_learning_launch',
                    executable='sensor_publisher',
                    name='sensor_pub',
                    output='screen',
                    parameters=[{'publish_rate': rate, 'sensor_name': drone_name}]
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
                )
            ]
        )
        actions.append(group)

    return LaunchDescription(actions)
