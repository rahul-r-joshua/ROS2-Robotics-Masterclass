# 🤖 ROS2-Robotics-Masterclass: Zero to Autonomous Robotics

A complete, production-grade ROS 2 Humble curriculum and virtual autonomous delivery robot capstone system, engineered side-by-side in both **Python (`rclpy`)** and **Modern C++ (`rclcpp`)**.

---

## 🦾 Project Overview

This repository provides an end-to-end robotics learning platform and reference implementation for **ROS 2 Humble**. It systematically guides developers from core ROS 2 primitives (nodes, topics, services, actions, parameters, launch systems, and TF2/URDF) through to advanced production patterns (managed lifecycle determinism, custom IDL interfaces, QoS policies, and multi-robot architectures), culminating in a full **Virtual Autonomous Delivery Robot (`SimpleBot`) Capstone System**.

**Key Highlights:**
- ⚡ **Dual-Stack Python & C++:** Every single node, publisher, subscriber, service server/client, action server/client, parameter callback, and transform listener implemented in both languages side-by-side.
- 🤖 **Virtual Delivery Robot Capstone:** Complete autonomous mission dispatching, dynamic kinematic transform broadcasting, battery telemetry model, and automated safety watchdog interlock.
- 📐 **3D Kinematics & TF2 Visualizer:** Full SimpleBot URDF model, static/dynamic coordinate frame trees, and pre-configured RViz2 3D visualization.
- 📦 **Zero Simulation Overhead:** Fully functional headless drivers and state publishers—no heavy physics simulator or discrete GPU required.
- 🧪 **1-Click Live Verification:** Automated end-to-end test suite (`python3 scripts/verify_all_lessons.py`) that tests all 10 lessons simultaneously across live DDS processes.

---

## ✨ System in Action

The real-time terminal demonstration below showcases the automated workspace test suite verifying all 10 lessons, nodes, topics, actions, coordinate frames, and capstone dispatching:

<div align="center">
  <img src="assets/workspace_demo.gif" alt="ROS 2 Humble Workspace Live Verification Demo" width="100%"/>
</div>

---

## ✨ Features

- 🧠 **Nodes & Periodic Execution:** Subclassing `Node`, asynchronous timer loops, and graph inspection.
- 📡 **Velocity & Teleop Topics:** Continuous `geometry_msgs/Twist` streaming, safety clamping, and teleop multiplexing.
- 🔄 **Services & State Machines:** Two-way request-response transactions with defensive error handling.
- 🎯 **Navigation Actions:** Preemptible long-running goals with continuous distance feedback and client cancellation.
- ⚙️ **Dynamic Parameters & YAML:** Real-time parameter reconfiguration with registered validation callbacks.
- 🚀 **Python Launch Orchestration:** Multi-node launch pipelines, lifecycle event handlers, and multi-robot namespaces.
- 📐 **Spatial TF2 & URDF:** Kinematic trees (`world` $\to$ `robot_base` $\to$ `laser_sensor` $\to$ `camera_link`) with RViz2 visualization.
- 🔌 **Custom IDL Interfaces:** Strongly-typed `.msg`, `.srv`, and `.action` definitions with CMake typesupport.
- 🛡️ **Managed Lifecycle Nodes:** Deterministic state transitions (`unconfigured`, `inactive`, `active`, `finalized`).
- 🤖 **Delivery Robot Capstone:** Mission manager dispatcher, transient local QoS status telemetry, and active safety emergency stop.

---

## 📋 Prerequisites

- 🐧 **Ubuntu 22.04 LTS** (Jammy Jellyfish)
- 🌐 **ROS 2 Humble Hawksbill** (Desktop or Base)
- 🐍 **Python 3.10+**
- 🛠️ **GCC / G++ 11+ (C++17)**
- 📦 `colcon`, `rosdep`, and `git`

---

## ⚙️ Installation & Setup

1️⃣ **Install ROS 2 Humble:**  
👉 [Official ROS 2 Humble Installation Guide](https://docs.ros.org/en/humble/Installation/Ubuntu-Install-Debians.html)

2️⃣ **Clone this repository:**
```bash
mkdir -p ~/ros2_basics_ws/src
cd ~/ros2_basics_ws
git clone https://github.com/rahul-r-joshua/ROS2-Robotics-Masterclass.git .
chmod +x scripts/*.sh
```
> ⚠️ **Important:** The `.` at the end clones the repository directly into your workspace root. The `chmod` command ensures all build and installation scripts are executable.

3️⃣ **Install dependencies:**
```bash
bash scripts/install_ros2_dependencies.sh
```

4️⃣ **Configure environment (Optional/Recommended):**
```bash
source scripts/setup_environment.sh
```
> 💡 *Sets `ROS_DOMAIN_ID=0`, `ROS_LOCALHOST_ONLY=1` to isolate lab traffic, and verifies that `colcon`, `ros2`, and `pytest` are ready.*

5️⃣ **Build the workspace:**
```bash
bash scripts/build_all.sh
source install/setup.bash
```
> 💡 *Need a fresh rebuild from scratch? Run `bash scripts/clean_build.sh` to remove `build/`, `install/`, and `log/` caches.*

6️⃣ **Run 1-Click Verification Test Suite:**
```bash
python3 scripts/verify_all_lessons.py
```
*Expected Result:*
```text
============================================================
ALL 10 LESSONS VERIFIED AND CONFIRMED 100% OPERATIONAL!
============================================================
```

---

## 📚 Complete 10-Lesson Curriculum Matrix

| # | Lesson Module | Core Concepts Covered | Python Implementation | Modern C++ Implementation | In-Depth Guide & Solution |
|:---:|:---|:---|:---|:---|:---:|
| **01** | **Workspace & Nodes** | Node Lifecycle, Periodic Wall Timers, Graph Introspection | `hello_node.py`<br>`companion_node.py` | `hello_node_cpp`<br>`companion_node_cpp` | [README](src/ros2_learning_nodes/README.md) • [Solution](src/ros2_learning_nodes/solutions/README.md) |
| **02** | **Topics & Velocity Control** | Pub/Sub, `Twist` Messages, Teleop Multiplexer, QoS | `velocity_publisher.py`<br>`velocity_subscriber.py` | `velocity_publisher_cpp`<br>`velocity_subscriber_cpp` | [README](src/ros2_learning_topics/README.md) • [Solution](src/ros2_learning_topics/solutions/README.md) |
| **03** | **Services & State Machines** | Two-Way Transactions, State Machines, Defensive Rejection | `robot_mode_service.py`<br>`calculator_server.py` | `robot_mode_service_cpp`<br>`calculator_server.cpp` | [README](src/ros2_learning_services/README.md) • [Solution](src/ros2_learning_services/solutions/README.md) |
| **04** | **Actions & Navigation** | Long-Running Goals, Continuous Feedback, Preemption | `move_distance_server.py`<br>`move_distance_client.py` | `move_distance_server_cpp`<br>`move_distance_client_cpp` | [README](src/ros2_learning_actions/README.md) • [Solution](src/ros2_learning_actions/solutions/README.md) |
| **05** | **Dynamic Parameters** | Runtime Parameter Callbacks, Range Validation, YAML Config | `configurable_robot.py`<br>`param_client.py` | `configurable_robot_cpp`<br>`param_client_cpp` | [README](src/ros2_learning_parameters/README.md) • [Solution](src/ros2_learning_parameters/solutions/README.md) |
| **06** | **Launch Systems** | Multi-Node Orchestration, Lifecycle Handlers, Namespaces | `demo.launch.py`<br>`multi_robot.launch.py` | `demo_cpp.launch.py`<br>`multi_robot_group` | [README](src/ros2_learning_launch/README.md) • [Solution](src/ros2_learning_launch/solutions/README.md) |
| **07** | **TF2 & SimpleBot URDF** | Spatial Frames, Dynamic Broadcasters, Lookups, RViz2 | `dynamic_broadcaster.py`<br>`sensor_listener.py` | `dynamic_broadcaster_cpp`<br>`sensor_listener_cpp` | [README](src/ros2_learning_tf2/README.md) • [Solution](src/ros2_learning_tf2/solutions/README.md) |
| **08** | **Custom Interfaces** | Custom `.msg`, `.srv`, `.action` IDL Definitions & Typesupport | `battery_guard_node.py` | `battery_guard_node_cpp` | [README](src/ros2_learning_interfaces/README.md) • [Solution](src/ros2_learning_interfaces/solutions/README.md) |
| **09** | **Managed Lifecycle Nodes** | Deterministic FSM (`unconfigured`, `inactive`, `active`) | `lifecycle_sensor_node.py`<br>`watchdog_manager.py` | `lifecycle_sensor_node_cpp`<br>`watchdog_manager_cpp` | [README](src/ros2_learning_lifecycle/README.md) • [Solution](src/ros2_learning_lifecycle/solutions/README.md) |
| **10** | **Capstone Delivery Robot** | Autonomous Virtual Delivery Robot, Safety Interlock | `delivery_robot_node.py`<br>`mission_manager.py` | `delivery_robot_node_cpp`<br>`safety_watchdog_cpp` | [README](src/ros2_learning_capstone/README.md) • [Solution](src/ros2_learning_capstone/solutions/README.md) |

---

## 📖 Master Reference Documentation (`Master_Readme.md`)

For an exhaustive theoretical breakdown, ROS 2 architecture deep-dives, sequential per-lesson command walk-throughs, and complete solution manuals, refer to the comprehensive [**Master Reference Guide (`src/Master_Readme.md`)**](src/Master_Readme.md).

> 💡 **What’s inside `Master_Readme.md`?**
> - In-depth ROS 2 architectural diagrams and middleware (DDS) explanations.
> - Side-by-side Python (`rclpy`) vs C++ (`rclcpp`) design patterns and idioms.
> - Full troubleshooting matrix and hands-on terminal command logs for all 10 lessons.

---

## 🤖 Capstone Project: Virtual Autonomous Delivery Robot

The capstone project combines all 10 curriculum modules into a full-scale autonomous delivery robot system (`SimpleBot`):
- **Spatial Kinematics & TF2 (Lesson 07):** Continuous coordinate frames broadcasting (`world` $\to$ `delivery_bot_01`).
- **Transient Local QoS Telemetry (Lessons 08, 10):** Real-time battery and state streaming on `/robot/status`.
- **Autonomous Mission Manager (Lessons 03, 04, 10):** Dispatches target waypoints via ROS 2 Actions and monitors distance progress.
- **Active Safety Watchdog (Lessons 05, 10):** Automated emergency brake trigger whenever battery drops below the 20.0% critical threshold.

---

## 🚀 How to Run (Step-by-Step Hands-On)

### 📦 Lesson 01: Nodes & Periodic Timers
```bash
# Terminal 1 — Run Primary Hello Node (Python or C++)
source /opt/ros/humble/setup.bash && source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_nodes hello_node_cpp
```
```bash
# Terminal 2 — Run Companion Node
source /opt/ros/humble/setup.bash && source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_nodes companion_node
```

---

### 📦 Lesson 02: Topics & Velocity Streaming
```bash
# Terminal 1 — Publish Velocity Commands
source /opt/ros/humble/setup.bash && source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_topics velocity_publisher
```
```bash
# Terminal 2 — Run Velocity Subscriber
source /opt/ros/humble/setup.bash && source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_topics velocity_subscriber
```

---

### 📦 Lesson 03: Service State Machines
```bash
# Terminal 1 — Start Robot Mode Service Server
source /opt/ros/humble/setup.bash && source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_services robot_mode_service_cpp
```
```bash
# Terminal 2 — Request State Transition
source /opt/ros/humble/setup.bash && source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_services robot_mode_client start
```

---

### 📦 Lesson 04: Distance Actions & Feedback
```bash
# Terminal 1 — Start Action Server
source /opt/ros/humble/setup.bash && source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_actions move_distance_action_server_cpp
```
```bash
# Terminal 2 — Send 5m Goal with 1.0 m/s Speed
source /opt/ros/humble/setup.bash && source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_actions move_distance_action_client 5.0 1.0
```

---

### 📦 Lesson 05: Dynamic Parameters & YAML Config
```bash
# Terminal 1 — Start Configurable Node
source /opt/ros/humble/setup.bash && source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_parameters configurable_robot_node_cpp
```
```bash
# Terminal 2 — Dynamically Reconfigure Parameters
ros2 param set /configurable_robot_node max_speed 2.5
```

---

### 📦 Lesson 06: Python Launch Orchestration
```bash
# Launch Multi-Robot Pipeline with Namespaces & Parameter YAML
source /opt/ros/humble/setup.bash && source ~/ros2_basics_ws/install/setup.bash
ros2 launch ros2_learning_launch multi_robot_group.launch.py
```

---

### 📦 Lesson 07: TF2 Transforms & RViz2 3D Visualizer
```bash
# Terminal 1 — Launch SimpleBot URDF with 3D RViz GUI
source /opt/ros/humble/setup.bash && source ~/ros2_basics_ws/install/setup.bash
ros2 launch ros2_learning_tf2 view_simplebot.launch.py use_rviz:=true
```
```bash
# Terminal 2 — Echo Real-Time Dynamic Coordinate Transform
source /opt/ros/humble/setup.bash && source ~/ros2_basics_ws/install/setup.bash
ros2 run tf2_ros tf2_echo world robot_base
```

---

### 📦 Lesson 08: Custom IDL Interfaces
```bash
# Terminal 1 — Start Battery Guard Node with Custom .msg and .srv
source /opt/ros/humble/setup.bash && source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_interfaces battery_guard_node_cpp
```
```bash
# Terminal 2 — Publish Custom Telemetry & Inspect IDL Interfaces
source /opt/ros/humble/setup.bash && source ~/ros2_basics_ws/install/setup.bash
ros2 topic pub --once -w 0 /robot/status ros2_learning_interfaces/msg/RobotStatus "{robot_name: 'SimpleBot', battery_percentage: 12.0, mode: 'IDLE', emergency_stop: false}"
ros2 interface show ros2_learning_interfaces/msg/RobotStatus
```

---

### 📦 Lesson 09: Managed Lifecycle Node FSM
```bash
# Terminal 1 — Start Managed Lifecycle Node
source /opt/ros/humble/setup.bash && source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_lifecycle lifecycle_sensor_node_cpp
```
```bash
# Terminal 2 — Trigger Deterministic State Transitions
ros2 lifecycle set /lifecycle_sensor_node configure
ros2 lifecycle set /lifecycle_sensor_node activate
```

---

### 📦 Lesson 10: Complete Capstone Delivery System
```bash
# Terminal 1 — Launch Autonomous Delivery Robot
source /opt/ros/humble/setup.bash && source ~/ros2_basics_ws/install/setup.bash
ros2 launch ros2_learning_capstone virtual_delivery_robot_cpp.launch.py movement_speed:=2.0
```
```bash
# Terminal 2 — Run Safety Watchdog
source /opt/ros/humble/setup.bash && source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_capstone safety_watchdog_node_cpp
```
```bash
# Terminal 3 — Reset & Resume Interlock (After E-Stop)
source /opt/ros/humble/setup.bash && source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_capstone emergency_stop_client RESET
```

---

## 🛠️ Quick Troubleshooting Checklist

| Issue | Cause | Solution |
| :--- | :--- | :--- |
| `Package 'ros2_learning_X' not found` | Terminal overlay environment not sourced | Run `source ~/ros2_basics_ws/install/setup.bash` |
| `waiting for service to become available...` | Server node in Terminal 1 is not running | Launch Terminal 1 server before running client calls |
| `Invalid frame ID passed to canTransform` | TF2 frame broadcasters not active | Keep Terminal 1 broadcaster actively running |
| Parameter change rejected | Value violated dynamic validation constraint | Pass valid parameter bounds (e.g. `0.1 <= max_speed <= 3.0`) |
| Robot locked in E-Stop | Low battery (<20%) safety watchdog triggered | Clear interlock with `ros2 run ros2_learning_capstone emergency_stop_client RESET` |

---

## 📁 Repository Structure

```text
ros2_basics_ws/
├── README.md                          # Repository Landing Page (This File)
├── scripts/
│   ├── build_all.sh                   # Topological workspace build script
│   ├── clean_build.sh                 # Workspace build artifact & cache cleaner
│   ├── install_ros2_dependencies.sh   # Dependency installer
│   ├── setup_environment.sh           # Environment configuration script
│   └── verify_all_lessons.py          # Automated verification test suite
└── src/
    ├── Master_Readme.md               # Master reference documentation
    ├── ros2_learning_nodes/           # Lesson 01: Nodes & Timers
    ├── ros2_learning_topics/          # Lesson 02: Topics & Velocity Control
    ├── ros2_learning_services/        # Lesson 03: Services & State Machines
    ├── ros2_learning_actions/         # Lesson 04: Actions & Navigation
    ├── ros2_learning_parameters/      # Lesson 05: Dynamic Parameters & YAML
    ├── ros2_learning_launch/          # Lesson 06: Python Launch Systems
    ├── ros2_learning_tf2/             # Lesson 07: TF2 Coordinate Transforms & URDF
    ├── ros2_learning_interfaces/      # Lesson 08: Custom IDL Interfaces
    ├── ros2_learning_lifecycle/       # Lesson 09: Managed Lifecycle Nodes
    └── ros2_learning_capstone/        # Lesson 10: Virtual Delivery Robot Capstone
```

---

## 👤 Author & Maintainer

**Rahul Ramasamy**
- 🐙 **GitHub:** [https://github.com/rahul-r-joshua](https://github.com/rahul-r-joshua)
- 🌐 **Portfolio:** [https://rahul-r-joshua.github.io/portfolio/](https://rahul-r-joshua.github.io/portfolio/)
- 💼 **LinkedIn:** [https://www.linkedin.com/in/rahul-ramasamy-in/](https://www.linkedin.com/in/rahul-ramasamy-in/)
- 📧 **Email:** [rahul.r.joshua123@gmail.com](mailto:rahul.r.joshua123@gmail.com)

---

## 💬 Support & Contact

For any bugs, issues, questions, or improvements, please feel free to open an issue or contact me directly via email or LinkedIn!
# ROS2-Robotics-Masterclass
