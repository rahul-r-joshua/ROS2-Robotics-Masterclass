"""
Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
"""

from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, LogInfo
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node


def generate_launch_description():
    robot_name_arg = DeclareLaunchArgument(
        'robot_name',
        default_value='delivery_bot_01',
        description='Identification name for the delivery robot.'
    )
    movement_speed_arg = DeclareLaunchArgument(
        'movement_speed',
        default_value='1.0',
        description='Simulated robot speed in m/s.'
    )
    auto_start_arg = DeclareLaunchArgument(
        'auto_start',
        default_value='true',
        description='Automatically start the mission sequence.'
    )

    robot_name = LaunchConfiguration('robot_name')
    movement_speed = LaunchConfiguration('movement_speed')
    auto_start = LaunchConfiguration('auto_start')

    return LaunchDescription([
        robot_name_arg,
        movement_speed_arg,
        auto_start_arg,

        LogInfo(msg=['Starting Level 1 Capstone (C++): Virtual Delivery Robot']),

        Node(
            package='ros2_learning_capstone',
            executable='delivery_robot_node_cpp',
            name='delivery_robot_node',
            output='screen',
            parameters=[{
                'robot_name': robot_name,
                'movement_speed': movement_speed
            }]
        ),
        Node(
            package='ros2_learning_capstone',
            executable='mission_manager_node_cpp',
            name='mission_manager_node',
            output='screen',
            parameters=[{
                'auto_start': auto_start
            }]
        ),
    ])
