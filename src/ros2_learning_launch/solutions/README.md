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
2. Encapsulates `sensor_publisher` and `system_monitor` instances per drone.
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
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 launch ~/ros2_basics_ws/src/ros2_learning_launch/solutions/multi_robot_group.launch.py
```

### Terminal 2: Inspect Active Namespaced Nodes
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 node list
```

**Expected Node List:**
```text
/drone_1/sensor_pub
/drone_1/sys_mon
/drone_2/sensor_pub
/drone_2/sys_mon
/drone_3/sensor_pub
/drone_3/sys_mon
```

### Terminal 3: Inspect Namespaced Topics
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 topic list
```

**Expected Topic Output:**
```text
/drone_1/sensor/raw_data
/drone_2/sensor/raw_data
/drone_3/sensor/raw_data
```

---

## 🛠️ Troubleshooting

| Issue | Cause | Fix |
| :--- | :--- | :--- |
| `Executable 'sensor_publisher' not found` | Package not compiled or executable not installed in CMakeLists.txt | Run `colcon build --symlink-install --packages-select ros2_learning_launch` and source install/setup.bash |
| Topics are not namespaced | Missing `PushRosNamespace` inside `GroupAction` | Wrap each fleet member in `GroupAction(actions=[PushRosNamespace(name), ...])` |

---

⬅️ **Back to:** [Lesson 06: Python Launch Systems](../README.md)
