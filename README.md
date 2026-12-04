# 🤖 ROS2-Robotics-Masterclass: Zero to Autonomous Robotics

A complete, production-grade ROS 2 Humble curriculum and virtual autonomous delivery robot capstone system, engineered side-by-side in both **Python (`rclpy`)** and **Modern C++ (`rclcpp`)**.

**Author:** Rahul Ramasamy  
**Email:** rahul.r.joshua123@gmail.com  
**GitHub:** [https://github.com/rahul-r-joshua](https://github.com/rahul-r-joshua)  
**Portfolio:** [https://rahul-r-joshua.github.io/portfolio/](https://rahul-r-joshua.github.io/portfolio/)  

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
- 📐 **Spatial TF2 & URDF:** Kinematic trees (`world` $\to$ `base_footprint` $\to$ `robot_base` $\to$ `laser_sensor` / `imu_link` / `camera_link`) with RViz2 visualization.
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
git clone https://github.com/rahul-r-joshua/ROS2-Robotics-Masterclass.git ~/ros2_basics_ws
cd ~/ros2_basics_ws
chmod +x scripts/*.sh scripts/*.py
```
> ⚠️ **Important:** Clone directly into `~/ros2_basics_ws` (do not pre-create `~/ros2_basics_ws/src` beforehand, or `git clone` will see a non-empty directory). Make sure you stay in `~/ros2_basics_ws` when running all `scripts/...` commands below.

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

6️⃣ **Run 1-Click Verification Test Suite (from `~/ros2_basics_ws`):**
```bash
cd ~/ros2_basics_ws
python3 scripts/verify_all_lessons.py
```
*Expected Result:*
```text
============================================================
ALL 10 LESSONS VERIFIED AND CONFIRMED 100% OPERATIONAL!
============================================================
```

> [!TIP]
> **Want to Build Lessons 01–10 Yourself From Scratch (Without Package Overlap)?**
>
> Because the cloned repository already includes all 10 finished packages in `src/`, **do not** create new duplicate `ros2_learning_*` packages directly alongside them. Instead:
>
> - **To run everything as-is:** Keep the repo as-is and follow the commands below (press `Ctrl+C` between lessons, or isolate terminals with separate `ROS_DOMAIN_ID` values).
> - **To code Lessons 01–10 from scratch inside `~/ros2_basics_ws`:** Follow **Step 0** at the start of [Lesson 01](src/ros2_learning_nodes/README.md) (`clean_build.sh`, move `src/` to `src_backup/`, add `COLCON_IGNORE`, create an empty `src/`, and open a fresh terminal).

---

## 📚 Complete 10-Lesson Curriculum Matrix

| # | Lesson Module | Core Concepts Covered | Python Implementation | Modern C++ Implementation | In-Depth Guide & Solution |
|:---:|:---|:---|:---|:---|:---:|
| **01** | **Workspace & Nodes** | Node Lifecycle, Periodic Wall Timers, Graph Introspection | `hello_node.py`<br>`companion_node.py` | `hello_node_cpp`<br>`companion_node_cpp` | [README](src/ros2_learning_nodes/README.md) • [Solution](src/ros2_learning_nodes/solutions/README.md) |
| **02** | **Topics & Velocity Control** | Pub/Sub, `Twist` Messages, Teleop Multiplexer, QoS | `velocity_publisher.py`<br>`velocity_subscriber.py` | `velocity_publisher_cpp`<br>`velocity_subscriber_cpp` | [README](src/ros2_learning_topics/README.md) • [Solution](src/ros2_learning_topics/solutions/README.md) |
| **03** | **Services & State Machines** | Two-Way Transactions, State Machines, Defensive Rejection | `robot_mode_service.py`<br>`calculator_server.py` | `robot_mode_service_cpp`<br>`calculator_server_cpp` | [README](src/ros2_learning_services/README.md) • [Solution](src/ros2_learning_services/solutions/README.md) |
| **04** | **Actions & Navigation** | Long-Running Goals, Continuous Feedback, Preemption | `move_distance_action_server.py`<br>`move_distance_action_client.py` | `move_distance_action_server_cpp`<br>`move_distance_action_client_cpp` | [README](src/ros2_learning_actions/README.md) • [Solution](src/ros2_learning_actions/solutions/README.md) |
| **05** | **Dynamic Parameters** | Runtime Parameter Callbacks, Range Validation, YAML Config | `configurable_robot_node.py` | `configurable_robot_node_cpp` | [README](src/ros2_learning_parameters/README.md) • [Solution](src/ros2_learning_parameters/solutions/README.md) |
| **06** | **Launch Systems** | Multi-Node Orchestration, Lifecycle Handlers, Namespaces | `demo.launch.py`<br>`namespaced.launch.py` | `demo_cpp.launch.py`<br>`hybrid_demo.launch.py` | [README](src/ros2_learning_launch/README.md) • [Solution](src/ros2_learning_launch/solutions/README.md) |
| **07** | **TF2 & SimpleBot URDF** | Spatial Frames, Dynamic Broadcasters, Lookups, RViz2 | `dynamic_frame_broadcaster.py`<br>`sensor_coordinate_listener.py` | `dynamic_frame_broadcaster_cpp`<br>`sensor_coordinate_listener_cpp` | [README](src/ros2_learning_tf2/README.md) • [Solution](src/ros2_learning_tf2/solutions/README.md) |
| **08** | **Custom Interfaces** | Custom `.msg`, `.srv`, `.action` IDL Definitions & Typesupport | `RobotStatus.msg`<br>`SetRobotMode.srv` | `MoveDistance.action`<br>`ExecuteTask.action` | [README](src/ros2_learning_interfaces/README.md) • [Solution](src/ros2_learning_interfaces/solutions/README.md) |
| **09** | **Managed Lifecycle Nodes** | Deterministic FSM (`unconfigured`, `inactive`, `active`) | `lifecycle_sensor_node.py`<br>`lifecycle_manager_node.py` | `lifecycle_sensor_node_cpp`<br>`lifecycle_manager_node_cpp` | [README](src/ros2_learning_lifecycle/README.md) • [Solution](src/ros2_learning_lifecycle/solutions/README.md) |
| **10** | **Capstone Delivery Robot** | Autonomous Virtual Delivery Robot, Safety Interlock | `delivery_robot_node.py`<br>`mission_manager_node.py` | `delivery_robot_node_cpp`<br>`mission_manager_node_cpp` | [README](src/ros2_learning_capstone/README.md) • [Solution](src/ros2_learning_capstone/solutions/README.md) |

---

## 📖 Master Reference Documentation (`Master_Readme.md`)

For an exhaustive theoretical breakdown, ROS 2 architecture deep-dives, and sequential per-lesson command walk-throughs, refer to the comprehensive [**Master Reference Guide (`src/Master_Readme.md`)**](src/Master_Readme.md). (Challenge solutions and their commands live inside each lesson's `solutions/README.md`.)

> [!NOTE]
> **What’s inside `Master_Readme.md`?**
>
> - Complete 10-lesson curriculum index and detailed helper script guide (`build_all.sh`, `clean_build.sh`, `verify_all_lessons.py`, `setup_environment.sh`).
> - Side-by-side Python (`rclpy`) vs C++ (`rclcpp`) architecture comparison and multi-terminal / DDS runtime behavior notes.
> - Sequential step-by-step terminal commands with plain-English explanations and verified expected outputs for all 10 lessons. *(Per-lesson Mermaid architecture diagrams and troubleshooting tables are inside each lesson's `README.md`.)*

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
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_nodes hello_node_cpp
```
*What this runs:* Starts the C++ `/hello_node_cpp` node, which prints a welcome message and a 1 Hz heartbeat log every second.

*Expected Output:*
```text
[INFO] [...] [hello_node_cpp]: Hello Rahul! Welcome to ROS 2 Robotics Learning Lab (C++).
[INFO] [...] [hello_node_cpp]: Heartbeat interval set to 1000 ms.
[INFO] [...] [hello_node_cpp]: Spinning C++ hello_node... Press Ctrl+C to stop.
[INFO] [...] [hello_node_cpp]: Heartbeat #1 - ROS 2 is running smoothly.
```

```bash
# Terminal 2 — Run Companion Node
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_nodes companion_node
```
*What this runs:* Starts a second Python node (`/companion_node`) alongside Terminal 1 so you can see multiple nodes running concurrently in the ROS 2 graph.

*Expected Output:*
```text
[INFO] [...] [companion_node]: Hello from companion node 'companion_node'!
[INFO] [...] [companion_node]: [companion_node] Companion tick #1
```

---

### 📦 Lesson 02: Topics & Velocity Streaming
```bash
# Terminal 1 — Publish Velocity Commands
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_topics velocity_publisher
```
*What this runs:* Continuously streams `geometry_msgs/msg/Twist` linear (`x`) and angular (`z`) velocity commands on `/robot/cmd_vel` at 5.0 Hz.

*Expected Output:*
```text
[INFO] [...] [velocity_publisher]: VelocityPublisher active on '/robot/cmd_vel' at 5.0 Hz.
[INFO] [...] [velocity_publisher]: Sent /robot/cmd_vel -> Linear X: 0.52 m/s, Angular Z: 0.30 rad/s
```

```bash
# Terminal 2 — Run Velocity Subscriber
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_topics velocity_subscriber
```
*What this runs:* Subscribes to `/robot/cmd_vel` and prints each incoming linear and angular speed sample received from Terminal 1.

*Expected Output:*
```text
[INFO] [...] [velocity_subscriber]: VelocitySubscriber waiting for commands on '/robot/cmd_vel'...
[INFO] [...] [velocity_subscriber]: [ROBOT SPEED] Linear: 0.52 m/s | Angular: 0.30 rad/s (Sample #1)
```

---

### 📦 Lesson 03: Service State Machines
```bash
# Terminal 1 — Start Robot Mode Service Server
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_services robot_mode_service_cpp
```
*What this runs:* Starts the C++ service server (starting in `IDLE` mode) and listens on `/robot/set_run_mode`, `/robot/pause_mode`, `/robot/resume_mode`, and `/robot/reset_mode`.

*Expected Output:*
```text
[INFO] [...] [robot_mode_service_cpp]: RobotModeServer (C++) initialized. Current state: [IDLE]
```

```bash
# Terminal 2 — Request State Transition
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_services robot_mode_client start
```
*What this runs:* Sends a `start` request to the running service server in Terminal 1 to transition the robot from `IDLE` to `RUNNING`.

*Expected Output:*
```text
[INFO] [...] [robot_mode_client]: [SUCCESS] Response: Transition successful. State is now [RUNNING].
```

---

### 📦 Lesson 04: Distance Actions & Feedback
```bash
# Terminal 1 — Start Action Server
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_actions move_distance_action_server_cpp
```
*What this runs:* Starts the C++ `/move_distance` action server and waits for navigation goals with distance and speed targets.

*Expected Output:*
```text
[INFO] [...] [move_distance_action_server]: Action Server 'move_distance' started (C++). Waiting for goals...
```

```bash
# Terminal 2 — Send 5m Goal with 1.0 m/s Speed
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_actions move_distance_action_client 5.0 1.0
```
*What this runs:* Sends a 5.0 m goal at 1.0 m/s to Terminal 1, prints live progress feedback every 0.25 s, and exits when the goal finishes.

*Expected Output:*
```text
[INFO] [...] [move_distance_action_client]: Sending goal: 5.0 m at 1.0 m/s
[INFO] [...] [move_distance_action_client]: Goal ACCEPTED by server, awaiting result...
[INFO] [...] [move_distance_action_client]: [CLIENT FEEDBACK] Current Distance: 0.25 m (5.0%)
...
[INFO] [...] [move_distance_action_client]: [CLIENT FEEDBACK] Current Distance: 5.00 m (100.0%)
[INFO] [...] [move_distance_action_client]: Success: True
[INFO] [...] [move_distance_action_client]: Total Distance: 5.00 m
```

---

### 📦 Lesson 05: Dynamic Parameters & YAML Config
```bash
# Terminal 1 — Start Configurable Node
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_parameters configurable_robot_node_cpp
```
*What this runs:* Starts `/configurable_robot_node` with default parameters (`robot_name: apollo_rover`, `max_speed: 1.00 m/s`, `update_rate: 2.0 Hz`) and validates live updates.

*Expected Output:*
```text
[INFO] [...] [configurable_robot_node]: Configurable Robot Node started (C++):
[INFO] [...] [configurable_robot_node]:   * robot_name  : apollo_rover
[INFO] [...] [configurable_robot_node]:   * max_speed   : 1.00 m/s
[INFO] [...] [configurable_robot_node]: [apollo_rover] Operating nominal: Max speed limit = 1.00 m/s @ 2.0 Hz
```

```bash
# Terminal 2 — Dynamically Reconfigure Parameters
source ~/ros2_basics_ws/install/setup.bash
ros2 param set /configurable_robot_node max_speed 2.5
```
*What this runs:* Updates `max_speed` from `1.0` to `2.5` m/s at runtime on the active node in Terminal 1 without restarting it.

*Expected Output:*
```text
Set parameter successful
```

---

### 📦 Lesson 06: Python Launch Orchestration
```bash
# Launch Multi-Node Pipeline with Arguments & Shutdown Handlers
source ~/ros2_basics_ws/install/setup.bash
ros2 launch ros2_learning_launch demo.launch.py
```
*What this runs:* Launches `sensor_publisher`, `data_processor`, and `system_monitor` together in one pipeline with coordinated `OnProcessExit` shutdown handling.

*Expected Output:*
```text
[INFO] [launch.user]: Launching Robot System: pioneer_bot
[sensor_publisher-1] [INFO] [...] [sensor_publisher]: SensorPublisher 'pioneer_bot' publishing on 'sensor/raw_data' at 2.0 Hz
[data_processor-2] [INFO] [...] [data_processor]: Processed: Raw=2.71 m | 5-pt Moving Average=2.71 m
[system_monitor-3] [INFO] [...] [system_monitor]: [MONITOR] Clearance safe: 2.71 m
```

---

### 📦 Lesson 07: TF2 Transforms & RViz2 3D Visualizer
```bash
# Terminal 1 — Launch SimpleBot URDF with 3D RViz GUI
source ~/ros2_basics_ws/install/setup.bash
ros2 launch ros2_learning_tf2 view_simplebot.launch.py use_rviz:=true
```
*What this runs:* Starts `robot_state_publisher`, `joint_state_publisher`, `static_world_broadcaster` (`world -> base_footprint`), and the 3D RViz2 window displaying SimpleBot (`base_footprint -> robot_base -> laser_sensor / imu_link / camera_link / left_wheel / right_wheel`).

*Expected Output:* Opens RViz2 showing SimpleBot and logs startup lines (`[joint_state_publisher]: Waiting for robot_description...` is normal startup behavior before `robot_description` arrives):
```text
[static_transform_publisher-3] [INFO] [...] [static_world_broadcaster]: Spinning until stopped - publishing transform
[robot_state_publisher-1] [INFO] [...] [robot_state_publisher]: got segment base_footprint
[robot_state_publisher-1] [INFO] [...] [robot_state_publisher]: got segment robot_base
[robot_state_publisher-1] [INFO] [...] [robot_state_publisher]: got segment laser_sensor
[joint_state_publisher-2] [INFO] [...] [joint_state_publisher]: Waiting for robot_description to be published on the robot_description topic...
```

```bash
# Terminal 2 — Echo Real-Time Dynamic Coordinate Transform
source ~/ros2_basics_ws/install/setup.bash
ros2 run tf2_ros tf2_echo world robot_base
```
*What this checks:* Queries TF2 for the chained transform `world -> base_footprint -> robot_base` (`z = +0.080 m` axle height above the floor). Press `Ctrl+C` to stop.

*Expected Output:*
```text
At time 0.0
- Translation: [0.000, 0.000, 0.080]
- Rotation: in Quaternion (xyzw) [0.000, 0.000, 0.000, 1.000]
- Rotation: in RPY (radian) [0.000, -0.000, 0.000]
```

---

### 📦 Lesson 08: Custom IDL Interfaces
```bash
# List Custom Interfaces in the Package
source ~/ros2_basics_ws/install/setup.bash
ros2 interface package ros2_learning_interfaces
```
*What this checks:* Lists every compiled custom `.msg`, `.srv`, and `.action` type exported by `ros2_learning_interfaces`.

*Expected Output:*
```text
ros2_learning_interfaces/msg/RobotStatus
ros2_learning_interfaces/action/MoveDistance
ros2_learning_interfaces/action/ExecuteTask
ros2_learning_interfaces/srv/SetRobotMode
```

```bash
# Inspect Custom RobotStatus Message Definition
source ~/ros2_basics_ws/install/setup.bash
ros2 interface show ros2_learning_interfaces/msg/RobotStatus
```
*What this checks:* Prints the fields and types inside the custom `RobotStatus` message definition.

*Expected Output:*
```text
string robot_name
float32 battery_percentage
string mode
bool emergency_stop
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
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_lifecycle lifecycle_sensor_node_cpp
```
*What this runs:* Starts `/lifecycle_sensor_node` in the `[UNCONFIGURED]` state so you can step it through configure and activate transitions from Terminal 2.

*Expected Output:*
```text
[INFO] [...] [lifecycle_sensor_node]: LifecycleSensorNode constructed. Current State: [UNCONFIGURED]
```

```bash
# Terminal 2 — Configure Lifecycle Node
source ~/ros2_basics_ws/install/setup.bash
ros2 lifecycle set /lifecycle_sensor_node configure
```
*What this runs:* Triggers the `configure` transition on `/lifecycle_sensor_node`, moving it from `unconfigured` to `inactive`.

*Expected Output:*
```text
Transitioning successful
```

```bash
# Terminal 2 — Activate Lifecycle Node
source ~/ros2_basics_ws/install/setup.bash
ros2 lifecycle set /lifecycle_sensor_node activate
```
*What this runs:* Triggers the `activate` transition so `/lifecycle_sensor_node` enters `active` and begins publishing 1 Hz sensor scans in Terminal 1.

*Expected Output:*
```text
Transitioning successful
```

---

### 📦 Lesson 10: Complete Capstone Delivery System
```bash
# Terminal 1 — Launch Autonomous Delivery Robot
source ~/ros2_basics_ws/install/setup.bash
ros2 launch ros2_learning_capstone virtual_delivery_robot_cpp.launch.py movement_speed:=2.0
```
*What this runs:* Launches the C++ `delivery_robot_node_cpp` and `mission_manager_node_cpp`, which automatically starts a simulated delivery mission at `2.0 m/s`.

*Expected Output:*
```text
[INFO] [launch.user]: Starting Level 1 Capstone (C++): Virtual Delivery Robot
[delivery_robot_node_cpp-1] [INFO] [...] [delivery_robot_node]: [ROBOT] Delivery Robot 'delivery_bot_01' online in mode [IDLE].
[delivery_robot_node_cpp-1] [INFO] [...] [delivery_robot_node]: [ROBOT] Mode set to [RUNNING].
[delivery_robot_node_cpp-1] [INFO] [...] [delivery_robot_node]: [ROBOT] Progress: 20%
```

```bash
# Terminal 2 — Monitor Real-Time Telemetry
source ~/ros2_basics_ws/install/setup.bash
ros2 topic echo /robot/status
```
*What this checks:* Streams live `RobotStatus` telemetry (`robot_name`, `battery_percentage`, `mode`, `emergency_stop`) from `/robot/status`.

*Expected Output:*
```text
robot_name: delivery_bot_01
battery_percentage: 99.5999984741211
mode: RUNNING
emergency_stop: false
---
```

```bash
# Terminal 3 — Trigger Safety Emergency Stop
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_capstone emergency_stop_client_cpp EMERGENCY_STOP
```
*What this runs:* Sends an `EMERGENCY_STOP` request to halt `delivery_bot_01` immediately and lock motion until reset.

*Expected Output:*
```text
[ERROR] [...] [emergency_stop_client]: [E-STOP TRIGGERED] EMERGENCY STOP TRIGGERED! All motion disabled.
```

```bash
# Terminal 3 — Reset Safety Interlock
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_capstone emergency_stop_client_cpp RESET
```
*What this runs:* Clears the emergency stop interlock and returns `delivery_bot_01` to the `IDLE` state.

*Expected Output:*
```text
[INFO] [...] [emergency_stop_client]: [SUCCESS] System reset to IDLE.
```

> 💡 **Challenge Solutions:** All challenge solution implementations and their run commands are inside each lesson's `solutions/README.md` (linked in the Curriculum Matrix above).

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

