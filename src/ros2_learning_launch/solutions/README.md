# Lesson 06 Solution: Multi-Robot Fleet Launch

**Author & Maintainer:** **Rahul Ramasamy**  
- **GitHub:** [https://github.com/rahul-r-joshua](https://github.com/rahul-r-joshua)  
- **Portfolio:** [https://rahul-r-joshua.github.io/portfolio/](https://rahul-r-joshua.github.io/portfolio/)  
- **LinkedIn:** [https://www.linkedin.com/in/rahul-ramasamy-in/](https://www.linkedin.com/in/rahul-ramasamy-in/)  
- **Email:** [rahul.r.joshua123@gmail.com](mailto:rahul.r.joshua123@gmail.com)  

---

## 🎯 Solution Purpose

This challenge solution demonstrates advanced procedural multi-robot orchestration in ROS 2 using Python launch descriptions. Instead of manually copying and pasting XML or node blocks, Python loops dynamically generate namespaced node groups for a fleet of drones (`drone_1`, `drone_2`, `drone_3`), each running with an independent publishing rate:
1. Uses `launch.actions.GroupAction` and `launch_ros.actions.PushRosNamespace`.
2. Encapsulates `sensor_publisher`, `data_processor`, and `system_monitor` instances per drone.
3. Completely isolates topics to `/drone_1/...`, `/drone_2/...`, and `/drone_3/...`.

---

## 📂 File Location & Creation Commands

### Step 1: Open Terminal and Create Solution Folder
Open **Terminal 1**:
```bash
mkdir -p ~/ros2_basics_ws/src/ros2_learning_launch/solutions
cd ~/ros2_basics_ws/src/ros2_learning_launch/solutions
touch multi_robot_group.launch.py
chmod +x multi_robot_group.launch.py
gedit multi_robot_group.launch.py &
```

### Step 2: Paste Complete Solution Code
Paste the following complete Python code into `multi_robot_group.launch.py`, then save (`Ctrl+S`) and close `gedit`:

```python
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
```

---

## 🔨 Build & Sourcing Instructions

Run in **Terminal 1**:
```bash
cd ~/ros2_basics_ws
source /opt/ros/humble/setup.bash
colcon build --symlink-install --packages-select ros2_learning_launch
source ~/ros2_basics_ws/install/setup.bash
```

---

## 🚀 Execution & Verification (Multi-Terminal)

### Terminal 1: Launch the Multi-Robot Fleet
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 launch ros2_learning_launch multi_robot_group.launch.py
```
*What this runs:* Starts 9 nodes at once—3 drones (`drone_1`, `drone_2`, `drone_3`), each with its own publisher (`1.0`, `3.0`, `5.0 Hz`), processor, and safety monitor.
*Expected Output:*
```text
[INFO] [launch]: All log files can be found below /home/ajay/.ros/log/...
[INFO] [launch]: Default logging verbosity is set to INFO
[INFO] [sensor_publisher-1]: process started with pid [...]
...
[INFO] [system_monitor-9]: process started with pid [...]
[sensor_publisher-7] [INFO] [drone_3.sensor_pub]: SensorPublisher 'drone_3' publishing on 'sensor/raw_data' at 5.0 Hz
[sensor_publisher-4] [INFO] [drone_2.sensor_pub]: SensorPublisher 'drone_2' publishing on 'sensor/raw_data' at 3.0 Hz
[sensor_publisher-1] [INFO] [drone_1.sensor_pub]: SensorPublisher 'drone_1' publishing on 'sensor/raw_data' at 1.0 Hz
```

### Terminal 2: Inspect Active Namespaced Nodes
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 node list
```
*What this checks:* Verifies all 9 nodes are running and cleanly separated into `/drone_1/`, `/drone_2/`, and `/drone_3/` namespaces.
*Expected Output:*
```text
/drone_1/data_proc
/drone_1/sensor_pub
/drone_1/sys_mon
/drone_2/data_proc
/drone_2/sensor_pub
/drone_2/sys_mon
/drone_3/data_proc
/drone_3/sensor_pub
/drone_3/sys_mon
```

### Terminal 3: Inspect Namespaced Topics
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 topic list
```
*What this checks:* Confirms each drone has its own private `raw_data` and `filtered_data` topics so their sensor streams never mix.
*Expected Output:*
```text
/drone_1/sensor/filtered_data
/drone_1/sensor/raw_data
/drone_2/sensor/filtered_data
/drone_2/sensor/raw_data
/drone_3/sensor/filtered_data
/drone_3/sensor/raw_data
/parameter_events
/rosout
```

### Terminal 3 (Optional): Echo a Single Drone's Filtered Telemetry
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 topic echo --once /drone_1/sensor/filtered_data
```
*What this checks:* Reads one smoothed distance value from `drone_1` only, proving the other drones' messages do not interfere.
*Expected Output:*
```text
data: 2.9800000190734863
---
```
*(Because each drone group uses `PushRosNamespace`, `/drone_1`, `/drone_2`, and `/drone_3` run identical nodes simultaneously without interfering with one another.)*

---

## 🛠️ Troubleshooting

| Issue | Cause | Fix |
| :--- | :--- | :--- |
| `Executable 'sensor_publisher' not found` | Package not compiled or executable not installed in CMakeLists.txt | Run `colcon build --symlink-install --packages-select ros2_learning_launch` and source install/setup.bash |
| Topics are not namespaced | Missing `PushRosNamespace` inside `GroupAction` | Wrap each fleet member in `GroupAction(actions=[PushRosNamespace(name), ...])` |

---

⬅️ **Back to:** [Lesson 06: Python Launch Systems](../README.md)
