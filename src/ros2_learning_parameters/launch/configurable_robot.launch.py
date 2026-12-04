"""
Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
"""

import os
from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch_ros.actions import Node


def generate_launch_description():
    pkg_share = get_package_share_directory('ros2_learning_parameters')
    param_file = os.path.join(pkg_share, 'config', 'robot_params.yaml')

    return LaunchDescription([
        # Launches the Python configurable robot node by default.
        # To launch the C++ version instead, change executable to 'configurable_robot_node_cpp'.
        Node(
            package='ros2_learning_parameters',
            executable='configurable_robot_node',  # Python node (or 'configurable_robot_node_cpp' for C++)
            name='configurable_robot_node',
            output='screen',
            parameters=[param_file]
        )
    ])
