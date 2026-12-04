"""
Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
"""

from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, EmitEvent, LogInfo, RegisterEventHandler
from launch.event_handlers import OnProcessExit
from launch.events import Shutdown
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node


def generate_launch_description():
    # Declare launch arguments configurable from CLI
    publish_rate_arg = DeclareLaunchArgument(
        'publish_rate',
        default_value='2.0',
        description='Sensor publishing frequency in Hertz.'
    )
    robot_name_arg = DeclareLaunchArgument(
        'robot_name',
        default_value='pioneer_bot',
        description='Robot identifier.'
    )
    use_sim_time_arg = DeclareLaunchArgument(
        'use_sim_time',
        default_value='false',
        description='Use simulation clock if true.'
    )

    publish_rate = LaunchConfiguration('publish_rate')
    robot_name = LaunchConfiguration('robot_name')
    use_sim_time = LaunchConfiguration('use_sim_time')

    sensor_publisher_node = Node(
        package='ros2_learning_launch',
        executable='sensor_publisher_cpp',
        name='sensor_publisher',
        output='screen',
        parameters=[{
            'publish_rate': publish_rate,
            'sensor_name': robot_name,
            'use_sim_time': use_sim_time
        }]
    )

    data_processor_node = Node(
        package='ros2_learning_launch',
        executable='data_processor_cpp',
        name='data_processor',
        output='screen',
        parameters=[{'use_sim_time': use_sim_time}]
    )

    system_monitor_node = Node(
        package='ros2_learning_launch',
        executable='system_monitor_cpp',
        name='system_monitor',
        output='screen',
        parameters=[{'use_sim_time': use_sim_time}]
    )

    # Clean shutdown of entire launch tree if primary sensor publisher exits
    shutdown_on_sensor_exit = RegisterEventHandler(
        event_handler=OnProcessExit(
            target_action=sensor_publisher_node,
            on_exit=[
                LogInfo(msg='[LAUNCH] sensor_publisher_cpp has terminated. Shutting down entire launch system...'),
                EmitEvent(event=Shutdown(reason='sensor_publisher_cpp exited'))
            ]
        )
    )

    return LaunchDescription([
        publish_rate_arg,
        robot_name_arg,
        use_sim_time_arg,
        LogInfo(msg=['Launching C++ Robot System: ', robot_name]),
        sensor_publisher_node,
        data_processor_node,
        system_monitor_node,
        shutdown_on_sensor_exit,
    ])
