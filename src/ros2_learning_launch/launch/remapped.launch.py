from launch import LaunchDescription
from launch_ros.actions import Node


def generate_launch_description():
    """Demonstrates topic remapping from 'sensor/raw_data' to 'training_robot/sonar'."""
    return LaunchDescription([
        Node(
            package='ros2_learning_launch',
            executable='sensor_publisher',
            name='remapped_sensor_publisher',
            output='screen',
            remappings=[
                ('sensor/raw_data', 'training_robot/sonar')
            ]
        ),
        Node(
            package='ros2_learning_launch',
            executable='data_processor',
            name='remapped_data_processor',
            output='screen',
            remappings=[
                ('sensor/raw_data', 'training_robot/sonar'),
                ('sensor/filtered_data', 'training_robot/filtered_sonar')
            ]
        ),
    ])
