from launch import LaunchDescription
from launch_ros.actions import LifecycleNode


def generate_launch_description():
    return LaunchDescription([
        LifecycleNode(
            package='ros2_learning_lifecycle',
            executable='lifecycle_sensor_node_cpp',
            name='lifecycle_sensor_node',
            namespace='',
            output='screen'
        )
    ])
