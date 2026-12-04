#!/usr/bin/env python3
"""
Launch file to visualize the SimpleBot URDF model and TF tree.
Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/

Starts:
1. robot_state_publisher (broadcasts TF transforms from URDF)
2. joint_state_publisher (publishes default wheel joint angles)
3. static_transform_publisher (connects world to base_footprint)
4. rviz2 (optional 3D visualizer, toggled via use_rviz argument)
"""

import os
from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.conditions import IfCondition
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node


def generate_launch_description():
    # Retrieve package share directory
    pkg_share = get_package_share_directory('ros2_learning_tf2')

    # Path to URDF and RViz configuration
    urdf_path = os.path.join(pkg_share, 'urdf', 'simplebot.urdf')
    rviz_config_path = os.path.join(pkg_share, 'rviz', 'simple.rviz')
    if not os.path.exists(rviz_config_path):
        rviz_config_path = os.path.join(pkg_share, 'rviz', 'simplebot.rviz')

    with open(urdf_path, 'r') as urdf_file:
        robot_description = urdf_file.read()

    # Launch configuration variables
    use_rviz = LaunchConfiguration('use_rviz')

    # Declare launch arguments
    declare_use_rviz_arg = DeclareLaunchArgument(
        'use_rviz',
        default_value='false',
        description='Whether to launch RViz2 for 3D visualization (optional)'
    )

    # 1. Robot State Publisher: calculates link transforms and publishes to /tf
    robot_state_publisher_node = Node(
        package='robot_state_publisher',
        executable='robot_state_publisher',
        name='robot_state_publisher',
        output='screen',
        parameters=[{'robot_description': robot_description}]
    )

    # 2. Joint State Publisher: publishes joint states for continuous wheel joints
    joint_state_publisher_node = Node(
        package='joint_state_publisher',
        executable='joint_state_publisher',
        name='joint_state_publisher',
        output='screen',
        parameters=[{'robot_description': robot_description}]
    )

    # 3. Static Transform Publisher: connects world -> base_footprint
    static_world_to_base_node = Node(
        package='tf2_ros',
        executable='static_transform_publisher',
        name='static_world_broadcaster',
        arguments=['--x', '0', '--y', '0', '--z', '0',
                   '--yaw', '0', '--pitch', '0', '--roll', '0',
                   '--frame-id', 'world', '--child-frame-id', 'base_footprint'],
        output='screen'
    )

    # 4. RViz2 visualization (Optional)
    rviz_node = Node(
        package='rviz2',
        executable='rviz2',
        name='rviz2',
        arguments=['-d', rviz_config_path],
        output='screen',
        condition=IfCondition(use_rviz)
    )

    return LaunchDescription([
        declare_use_rviz_arg,
        robot_state_publisher_node,
        joint_state_publisher_node,
        static_world_to_base_node,
        rviz_node
    ])
