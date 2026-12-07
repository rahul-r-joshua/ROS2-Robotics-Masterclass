# ROS 2 Robotics Learning Lab
## Level 1 — ROS 2 Fundamentals

**Author & Maintainer:** **Rahul Ramasamy**  
- **GitHub:** [https://github.com/rahul-r-joshua](https://github.com/rahul-r-joshua)  
- **Portfolio:** [https://rahul-r-joshua.github.io/portfolio/](https://rahul-r-joshua.github.io/portfolio/)  
- **LinkedIn:** [https://www.linkedin.com/in/rahul-ramasamy-in/](https://www.linkedin.com/in/rahul-ramasamy-in/)  
- **Email:** rahul.r.joshua123@gmail.com  

---

## 🌟 Overview & Pedagogical Philosophy

The **ROS 2 Robotics Learning Lab** is a professional, beginner-friendly, open-source robotics curriculum designed to guide learners from first principles to autonomous robotics engineering.

Rather than leaping into complex physics simulators or opaque navigation stacks, Level 1 focuses squarely on the foundational communication architecture, lifecycle patterns, and graph coordination mechanisms that underpin modern robotic systems.

### Core Principles
1. **Zero External Hardware Required:** Every lesson runs entirely inside standard Linux terminal sessions using pure software nodes and simulated topics.
2. **Experiment-Driven Progression:** Every concept is paired with hands-on CLI inspection commands (`echo`, `info`, `param set`, `call`, `send_goal`).
3. **Dual-Language Literacy:** Python (`rclpy`) and C++ (`rclcpp`) implementations are provided side-by-side to illustrate real-world robotics industry patterns.
4. **Dedicated Per-Terminal Commands:** Every terminal command is presented in its own fenced code block so learners can copy each step individually without confusion.
5. **Lightweight Custom Robot Modeling:** Lesson 07 introduces **SimpleBot**, a primitive differential-drive URDF robot model designed to teach TF2 transforms without heavy mesh dependencies.

---

## 💻 Tested & Supported Environment

- **Operating System:** Ubuntu 22.04.5 LTS (Jammy Jellyfish), 64-bit x86_64
- **ROS 2 Distribution:** ROS 2 Humble Hawksbill (LTS)
- **Python Version:** Python 3.10.12
- **C++ Standard:** C++17 (`gcc` / `g++` 11.4)
- **Build System:** `colcon` with `ament_cmake` & `ament_cmake_python`
- **Verification Status:** Live end-to-end multi-process verification passing 100% via `python3 scripts/verify_all_lessons.py`

---

## 🗺️ Level 1 Curriculum Index

| Lesson | Package Name | Languages | Topic | Key Concepts |
| :---: | :--- | :---: | :--- | :--- |
| **01** | [ros2_learning_nodes](#lesson-01--workspace--nodes-ros2_learning_nodes) | Python & C++ | **Workspace & Nodes** | Node creation, heartbeats, clean shutdown, CLI graph inspection |
| **02** | [ros2_learning_topics](#lesson-02--topics-publishers--subscribers-ros2_learning_topics) | Python & C++ | **Topics & Pub/Sub** | Decoupled streaming, `/robot/cmd_vel`, `geometry_msgs/Twist`, QoS |
| **03** | [ros2_learning_services](#lesson-03--services--clients-ros2_learning_services) | Python & C++ | **Services & Clients** | Request-Response, async Futures, robot mode state machine, calculator |
| **04** | [ros2_learning_actions](#lesson-04--actions--distance-navigation-ros2_learning_actions) | Python & C++ | **Actions & Feedback** | Preemptable tasks, goal handles, feedback streams, cancellation |
| **05** | [ros2_learning_parameters](#lesson-05--dynamic-parameters-ros2_learning_parameters) | Python & C++ | **Dynamic Parameters** | Parameter descriptors, dynamic callbacks, range validation |
| **06** | [ros2_learning_launch](#lesson-06--launch-orchestration-ros2_learning_launch) | Python & C++ | **Launch Systems** | Multi-node orchestration, launch arguments, remapping, namespaces |
| **07** | [ros2_learning_tf2](#lesson-07--tf2-transforms--simplebot-urdf-sequential-verification) | Python & C++ & URDF | **TF2 & SimpleBot URDF** | Coordinate frames, static/dynamic broadcasters, listener, RViz2 |
| **08** | [ros2_learning_interfaces](#lesson-08--custom-interfaces-ros2_learning_interfaces) | CMake / ROS IDL | **Custom Interfaces** | Defining custom `.msg`, `.srv`, `.action` types with pipeline generation |
| **09** | [ros2_learning_lifecycle](#lesson-09--managed-lifecycle-nodes-ros2_learning_lifecycle) | Python & C++ | **Managed Lifecycle Nodes** | Deterministic state machine (`unconfigured`, `inactive`, `active`) |
| **10** | [ros2_learning_capstone](#lesson-10--capstone-delivery-robot-ros2_learning_capstone) | Python & C++ | **Virtual Delivery Robot** | Integrated dispatch robot combining telemetry, tasks, and E-Stop |

---

## 🛠️ Helper Scripts — What They Do and When to Use Them

The repository provides automated helper scripts in `scripts/` to ensure a safe, reproducible developer experience.

### Script Summary Table

| Script | Purpose | When to Use | Needs Sudo? | Scope |
| :--- | :--- | :--- | :---: | :--- |
| `install_ros2_dependencies.sh` | Checks and installs system apt packages, ROS 2 base, and build tools | Initial setup on a clean Ubuntu 22.04 system | Yes (apt) | System (`/opt/ros/`, `/etc/apt/`) |
| `setup_environment.sh` | Configures safe local domain environment (`ROS_DOMAIN_ID=0`, `LOCALHOST_ONLY`) | Sourced before starting ROS sessions in multi-machine labs | No | Terminal Shell Session |
| `build_all.sh` | Builds interfaces first, then all remaining workspace packages with symlinks | After cloning, modifying source files, or updating interfaces | No | Workspace (`build/`, `install/`) |
| `clean_build.sh` | Safely removes generated artifacts (`build/`, `install/`, `log/`) | When dependencies or CMake targets are corrupted | No | Workspace Generated Files |
| `verify_all_lessons.py` | Headlessly spins up nodes across all lessons and validates runtime behavior | To verify end-to-end curriculum functionality | No | Runtime Processes |

---

### Detailed Helper Script Explanations

#### 1. `install_ros2_dependencies.sh`
1. **What it does:** Detects your OS release, verifies that ROS 2 Humble is installed, checks required build tools (`colcon`), verifies Python test tools via command and module fallbacks (`pytest`, `pytest-3`, `python3 -m pytest`, `python3 -m flake8`), and checks essential curriculum dependencies including `ros-humble-ros2lifecycle`, `graphviz`, `ros-humble-tf2-ros`, `ros-humble-tf2-tools`, `ros-humble-robot-state-publisher`, `ros-humble-joint-state-publisher`, `ros-humble-joint-state-publisher-gui`, and `ros-humble-rviz2`.
2. **Why it exists:** Prevents cryptic compile or runtime errors caused by missing system libraries, lifecycle CLI tools, or PDF generation utilities.
3. **When to use it:** When setting up a brand-new computer or virtual machine, or to audit prerequisites.
4. **When NOT to use it:** When running in an environment where ROS 2 Humble is already installed and you lack `sudo` privileges (the script performs non-destructive read checks first).
5. **Whether it needs sudo:** Only when installing missing apt packages. Non-privileged dependency checks run without sudo.
6. **System vs. Workspace:** System-level changes (`/opt/ros/humble/` and `/etc/apt/`).
7. **Exact command:**
   ```bash
   bash scripts/install_ros2_dependencies.sh
   ```
8. **Verification:** Script outputs `Dependency verification complete! Environment is ready.`.

#### 2. `setup_environment.sh`
1. **What it does:** Configures `ROS_DOMAIN_ID=0` and `ROS_LOCALHOST_ONLY=1` to prevent accidental network cross-talk with other robots or classmates on the local network.
2. **Why it exists:** Child bash shells cannot modify parent environment variables unless sourced.
3. **When to use it:** At the start of a terminal session or inside your `.bashrc`.
4. **When NOT to use it:** When you intentionally want to communicate across multiple physical machines over LAN.
5. **Whether it needs sudo:** No.
6. **System vs. Workspace:** Shell session environment variables only.
7. **Exact command:**
   ```bash
   source scripts/setup_environment.sh
   ```
8. **Verification:** Inspect environment with `echo $ROS_LOCALHOST_ONLY` (should output `1`).

#### 3. `build_all.sh`
1. **What it does:** Enforces topological build order: first compiles `ros2_learning_interfaces`, sources its generated messages, and then builds all remaining packages with `--symlink-install --parallel-workers 2` (and `CMAKE_BUILD_PARALLEL_LEVEL=2` so lower-RAM machines do not hang).
2. **Why it exists:** Packages that depend on custom messages will fail to build if interfaces have not been compiled and placed in the environment first.
3. **When to use it:** After creating new nodes, editing `CMakeLists.txt`, or changing `.msg`/`.srv`/`.action` files.
4. **When NOT to use it:** When you only edited Python node code in a package already built with `--symlink-install`.
5. **Whether it needs sudo:** No.
6. **System vs. Workspace:** Workspace-level only (`build/`, `install/`, `log/`).
7. **Exact command:**
   ```bash
   bash scripts/build_all.sh
   source install/setup.bash
   ```
8. **Verification:** Script outputs `Build finished successfully!`.

#### 4. `clean_build.sh`
1. **What it does:** Safely deletes generated directories (`build/`, `install/`, `log/`).
2. **Why it exists:** Removes cached CMake state or obsolete Python egg-info when major refactors cause build conflicts.
3. **When to use it:** When experiencing CMake caching errors or after renaming files/packages.
4. **When NOT to use it:** For routine edits; doing so forces a full re-compilation of all packages. Never deletes `src/` or source code.
5. **Whether it needs sudo:** No.
6. **System vs. Workspace:** Workspace-level generated artifacts only.
7. **Exact command:**
   ```bash
   bash scripts/clean_build.sh
   ```
8. **Verification:** `ls -d build install log` reports no such directories.

#### 5. `verify_all_lessons.py`
1. **What it does:** Runs automated live runtime checks across all 10 lessons by spinning up nodes in background subprocesses, executing service calls, sending action goals, validating dynamic parameters, testing launch lifecycle coordination, checking TF2 coordinate transforms, verifying lifecycle state transitions, and triggering capstone emergency stops.
2. **Why it exists:** Guarantees that the entire 10-lesson curriculum is fully operational end-to-end on the user's computer.
3. **When to use it:** To ensure all nodes, publishers, action servers, and services function properly.
4. **When NOT to use it:** While other ROS nodes are already running in other terminals (could cause port or node name conflicts).
5. **Whether it needs sudo:** No.
6. **System vs. Workspace:** Runtime only; launches local processes and terminates them cleanly.
7. **Exact command:**
   ```bash
   python3 scripts/verify_all_lessons.py
   ```
8. **Verification:** Outputs `ALL 10 LESSONS VERIFIED AND CONFIRMED 100% OPERATIONAL!`.

---

## 🚀 Quick Start Guide

### Step 1: Create Workspace & Clone Repository
```bash
mkdir -p ~/ros2_basics_ws/src
cd ~/ros2_basics_ws/src
```

### Step 2: Install System Dependencies
```bash
cd ~/ros2_basics_ws
bash scripts/install_ros2_dependencies.sh
```

### Step 3: Build the Workspace
```bash
cd ~/ros2_basics_ws
bash scripts/build_all.sh
source install/setup.bash
```

### Step 4: Run Curriculum Live Verification
Complete verification encompasses all 10 lessons. The verification workflow consists of three automated stages:
1. **Dependency Verification:**
   ```bash
   bash scripts/install_ros2_dependencies.sh
   ```
2. **Topological Build Verification:**
   ```bash
   bash scripts/build_all.sh
   source install/setup.bash
   ```
3. **End-to-End Multi-Process Verification:**
   ```bash
   python3 scripts/verify_all_lessons.py
   ```
   *Expected Output:* `ALL 10 LESSONS VERIFIED AND CONFIRMED 100% OPERATIONAL!` (validating all nodes, topics, services, actions, parameters, launch life-cycle coordination, TF2 transforms, lifecycle nodes, and capstone dispatch).

---

## ⚙️ Known & Required Runtime Behaviors

To maintain stability, avoid race conditions, and adhere to production ROS 2 architectural standards, the codebase incorporates the following required runtime design behaviors:

1. **Action Server Thread Management (Lesson 04):**
   - The C++ action server (`MoveDistanceActionServer`) explicitly owns and manages its goal execution thread via `std::thread execution_thread_`.
   - **No Detached Threads:** Avoids unmanaged raw `std::thread{...}.detach()` to prevent thread leaks, race conditions, and memory corruption upon node termination.
   - **Clean Shutdown:** Destructor `~MoveDistanceActionServer()` safely joins the execution thread before node destruction, and the loop is guarded by `rclcpp::ok()`.
   - Any prior executing thread is cleanly joined before accepting and launching a subsequent goal.

2. **Action Client Shutdown Pattern (Lesson 04):**
   - `move_distance_action_client.py` sets a state flag (`self.is_done = True`) upon receiving the goal result inside `_get_result_callback`.
   - **No Callback Shutdown:** `rclpy.shutdown()` is never called from within an asynchronous executor callback, which would trigger unhandled executor shutdown exceptions.
   - The `main()` function spins the node in an executor loop until `self.is_done` evaluates to `True`, followed by deterministic destruction and `rclpy.shutdown()`.

3. **TF2 Lookup Timeout (Lesson 07):**
   - All coordinate lookups (`tf_buffer.lookup_transform` in Python and `tf_buffer_->lookupTransform` in C++) specify a non-zero timeout (`timeout=Duration(seconds=0.2)` / `tf2::durationFromSec(0.2)`).
   - **Startup Protection:** When coordinate broadcaster nodes and listener nodes spin up simultaneously, broadcasting frames over DDS incurs millisecond buffering delays. Specifying a 200 ms timeout eliminates premature `LookupException` and `ExtrapolationException` failures while the TF buffer populates.

4. **Telemetry QoS Durability & Reliability (Lesson 10 Capstone):**
   - The `/robot/status` topic publisher (`delivery_robot_node`) and subscribers (`mission_manager_node`, `safety_watchdog_node`) use a specialized Quality of Service profile:
     * **Durability:** `TRANSIENT_LOCAL`
     * **Reliability:** `RELIABLE`
     * **Depth:** `1`
   - **Late-Joining Subscriber Guarantee:** Standard volatile QoS drops messages published before a subscriber connects. With `TRANSIENT_LOCAL`, DDS retains the most recent heartbeat, allowing newly started monitoring tools or test scripts (`ros2 topic echo /robot/status --once`) to immediately receive the robot's current telemetry and operational mode without waiting up to 500 ms for the next periodic timer event.

5. **Launch Process Lifecycle Coordination (Lesson 06):**
   - In `ros2_learning_launch/launch/demo.launch.py`, an `OnProcessExit` event handler monitors the primary `sensor_publisher` node.
   - When `sensor_publisher` terminates, crashes, or is signaled to stop, the handler emits a `Shutdown` event.
   - This ensures that downstream dependent nodes (`data_processor` and `system_monitor`) terminate cleanly rather than hanging indefinitely in a stale state processing non-existent sensor telemetry.

---

## 🖥️ Multi-Terminal Beginner Workflow

In ROS 2, nodes run as independent processes that communicate across a software data bus. This means you will frequently operate multiple terminal windows simultaneously.

```text
+-----------------------+     +-----------------------+     +-----------------------+
|      Terminal 1       |     |      Terminal 2       |     |      Terminal 3       |
|    Primary Server     |     |    Active Client /    |     |    CLI Inspection     |
|   Publisher / Launch  |     |   Subscriber / Node   |     |    (echo, info, list) |
+-----------------------+     +-----------------------+     +-----------------------+
```

### Terminal Rules:
1. **Always Source Underlay and Overlay:** Every new terminal tab or window must run:
   ```bash
   source ~/ros2_basics_ws/install/setup.bash
   ```
2. **Do Not Terminate Terminal 1 Prematurely:** A publisher or service server must remain running in Terminal 1 for Terminal 2 to communicate with it.
3. **Use Terminal 3 for Introspection:** Keep Terminal 3 open to query the ROS 2 graph without interrupting your running processes.

---

## 🧩 C++ vs. Python Architecture Comparison

The curriculum provides both Python (`rclpy`) and C++ (`rclcpp`) implementations side-by-side in unified hybrid `ament_cmake` + `ament_cmake_python` packages using `include/<package>/*.hpp` and `src/*.cpp`:

| Architectural Concept | Python (`ament_cmake_python`) | C++ (`ament_cmake`) |
| :--- | :--- | :--- |
| **Package Definition** | `package.xml` + `CMakeLists.txt` (`ament_python_install_package`) | `package.xml` + `CMakeLists.txt` |
| **Source Directory** | `package_name/` (Python module) | `src/` (implementation) + `include/` (headers) |
| **Compilation Model** | Bytecode interpreted via Python 3 | Native ELF binary compiled via `g++` |
| **Base Node Class** | `rclpy.node.Node` | `rclcpp::Node` |
| **Memory Management** | Python Garbage Collector | Smart pointers (`std::shared_ptr`, `std::unique_ptr`) |
| **Execution Entry Point** | `install(PROGRAMS ...)` in `CMakeLists.txt` | `add_executable()` in `CMakeLists.txt` |

---

## 📚 Lesson Run Commands (Quick Reference & Step-by-Step Hands-On)

Every command below is isolated in its own dedicated code block. Clicking the copy button copies exactly one single command:

> [!TIP]
> **Running Ready-Made Code vs. Coding Lessons 01–10 From Scratch**
>
> - **To run & test every lesson immediately:** Use the commands below directly on your built `~/ros2_basics_ws` workspace. Always press **`Ctrl+C`** to stop the current lesson before starting the next (or isolate concurrent lessons with separate `export ROS_DOMAIN_ID=<n>` values).
> - **To rebuild Lessons 01–10 yourself from scratch without overlap:** Follow **Step 0** in [`ros2_learning_nodes/README.md`](ros2_learning_nodes/README.md) first (`bash scripts/clean_build.sh`, rename `src/` to `src_backup/` with `touch src_backup/COLCON_IGNORE`, recreate empty `src/`, and open a fresh terminal).

<a id="lesson-01--workspace--nodes-ros2_learning_nodes"></a>
### Lesson 01 — Workspace & Nodes (`ros2_learning_nodes`)

* **Package Directory:** [`ros2_learning_nodes/`](ros2_learning_nodes/)
* **Dedicated In-Depth Lesson Guide:** [`ros2_learning_nodes/README.md`](ros2_learning_nodes/README.md)
* **Source Code Files:**
  * Python Node: [`ros2_learning_nodes/ros2_learning_nodes/hello_node.py`](ros2_learning_nodes/ros2_learning_nodes/hello_node.py)
  * C++ Node: [`ros2_learning_nodes/src/hello_node.cpp`](ros2_learning_nodes/src/hello_node.cpp) & [`hello_node.hpp`](ros2_learning_nodes/include/ros2_learning_nodes/hello_node.hpp)
* **Graph Specifications:**
  * Node Names: `/hello_node` (Python), `/hello_node_cpp` (C++)
  * Behavior: Broadcasts periodic heartbeat messages via wall timer

#### Terminal 1 — Option A: Run Python Node
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_nodes hello_node
```
*What this runs:* Starts the Python `/hello_node` executable, which greets the user and prints a periodic 1 Hz heartbeat log.

*Expected Output:*
```text
[INFO] [...] [hello_node]: Hello Rahul! Welcome to ROS 2 Robotics Learning Lab.
[INFO] [...] [hello_node]: Heartbeat interval set to 1.0 second(s).
[INFO] [...] [hello_node]: Heartbeat #1 - ROS 2 is running smoothly.
[INFO] [...] [hello_node]: Heartbeat #2 - ROS 2 is running smoothly.
```

#### Terminal 1 — Option B: Run C++ Node
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_nodes hello_node_cpp
```
*What this runs:* Starts the compiled C++ `/hello_node_cpp` executable with the same 1 Hz heartbeat timer (run either Option A or Option B).

*Expected Output:*
```text
[INFO] [...] [hello_node_cpp]: Hello Rahul! Welcome to ROS 2 Robotics Learning Lab (C++).
[INFO] [...] [hello_node_cpp]: Heartbeat interval set to 1000 ms.
[INFO] [...] [hello_node_cpp]: Spinning C++ hello_node... Press Ctrl+C to stop.
[INFO] [...] [hello_node_cpp]: Heartbeat #1 - ROS 2 is running smoothly.
```

#### Terminal 2 — List Active Nodes
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 node list
```
*What this checks:* Queries the active ROS 2 computation graph to confirm the node from Terminal 1 is visible.

*Expected Output:* Prints `/hello_node` (if Option A is running) or `/hello_node_cpp` (if Option B is running):
```text
/hello_node
```

#### Terminal 3 — Option A: Inspect Python Node Info
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 node info /hello_node
```
*What this checks:* Inspects the publishers, subscribers, and parameter services exposed by the running Python `/hello_node`.

*Expected Output:*
```text
/hello_node
  Subscribers:

  Publishers:
    /parameter_events: rcl_interfaces/msg/ParameterEvent
    /rosout: rcl_interfaces/msg/Log
  Service Servers:
    /hello_node/describe_parameters: rcl_interfaces/srv/DescribeParameters
    ...
```

#### Terminal 3 — Option B: Inspect C++ Node Info
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 node info /hello_node_cpp
```
*What this checks:* Inspects the publishers, subscribers, and parameter services exposed by the running C++ `/hello_node_cpp`.

*Expected Output:*
```text
/hello_node_cpp
  Subscribers:
    /parameter_events: rcl_interfaces/msg/ParameterEvent
  Publishers:
    /parameter_events: rcl_interfaces/msg/ParameterEvent
    /rosout: rcl_interfaces/msg/Log
  Service Servers:
    /hello_node_cpp/describe_parameters: rcl_interfaces/srv/DescribeParameters
    ...
```

#### Additional: Companion Executables (Multi-Node Demonstration)

##### Terminal 1 — Option A: Run Companion Node (Python)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_nodes companion_node
```
*What this runs:* Starts a second Python node (`/companion_node`) that logs a periodic tick every 2 seconds.

*Expected Output:*
```text
[INFO] [...] [companion_node]: Hello from companion node 'companion_node'!
[INFO] [...] [companion_node]: [companion_node] Companion tick #1
```

##### Terminal 1 — Option B: Run Companion Node (C++)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_nodes companion_node_cpp
```
*What this runs:* Starts the C++ companion node (`/companion_node_cpp`) logging a periodic tick every 2 seconds.

*Expected Output:*
```text
[INFO] [...] [companion_node_cpp]: Hello from companion node 'companion_node_cpp'!
[INFO] [...] [companion_node_cpp]: [companion_node_cpp] Companion tick #1
```

> 💡 **Challenge Solutions (`second_node`):** See [ros2_learning_nodes/solutions/README.md](ros2_learning_nodes/solutions/README.md) for Python and C++ solution code and execution commands.

---

<a id="lesson-02--topics-publishers--subscribers-ros2_learning_topics"></a>
### Lesson 02 — Topics, Publishers & Subscribers (`ros2_learning_topics`)

* **Package Directory:** [`ros2_learning_topics/`](ros2_learning_topics/)
* **Dedicated In-Depth Lesson Guide:** [`ros2_learning_topics/README.md`](ros2_learning_topics/README.md)
* **Source Code Files:**
  * Python Publisher: [`ros2_learning_topics/ros2_learning_topics/velocity_publisher.py`](ros2_learning_topics/ros2_learning_topics/velocity_publisher.py)
  * Python Subscriber: [`ros2_learning_topics/ros2_learning_topics/velocity_subscriber.py`](ros2_learning_topics/ros2_learning_topics/velocity_subscriber.py)
  * C++ Publisher: [`ros2_learning_topics/src/velocity_publisher.cpp`](ros2_learning_topics/src/velocity_publisher.cpp)
  * C++ Subscriber: [`ros2_learning_topics/src/velocity_subscriber.cpp`](ros2_learning_topics/src/velocity_subscriber.cpp)
* **Topic Specifications:**
  * Topic: `/robot/cmd_vel` | Type: `geometry_msgs/msg/Twist` | QoS: `Reliable`, Depth `10`

#### Terminal 1 — Option A: Publish Velocity Commands (Python)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_topics velocity_publisher
```
*What this runs:* Starts the Python velocity publisher streaming `geometry_msgs/msg/Twist` commands onto `/robot/cmd_vel` at 5.0 Hz.

*Expected Output:*
```text
[INFO] [...] [velocity_publisher]: VelocityPublisher active on '/robot/cmd_vel' at 5.0 Hz.
[INFO] [...] [velocity_publisher]: Sent /robot/cmd_vel -> Linear X: 0.52 m/s, Angular Z: 0.30 rad/s
[INFO] [...] [velocity_publisher]: Sent /robot/cmd_vel -> Linear X: 0.54 m/s, Angular Z: 0.29 rad/s
```

#### Terminal 1 — Option B: Publish Velocity Commands (C++)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_topics velocity_publisher_cpp
```
*What this runs:* Starts the C++ velocity publisher streaming identical `Twist` commands onto `/robot/cmd_vel` at 5.0 Hz.

*Expected Output:*
```text
[INFO] [...] [velocity_publisher_cpp]: VelocityPublisher (C++) active on '/robot/cmd_vel' at 5.0 Hz.
[INFO] [...] [velocity_publisher_cpp]: Sent /robot/cmd_vel (C++) -> Linear X: 0.52 m/s, Angular Z: 0.30 rad/s
[INFO] [...] [velocity_publisher_cpp]: Sent /robot/cmd_vel (C++) -> Linear X: 0.54 m/s, Angular Z: 0.29 rad/s
```

#### Terminal 2 — Option A: Run Velocity Subscriber (Python)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_topics velocity_subscriber
```
*What this runs:* Subscribes to `/robot/cmd_vel` in Python and prints each received linear and angular velocity sample.

*Expected Output:*
```text
[INFO] [...] [velocity_subscriber]: VelocitySubscriber waiting for commands on '/robot/cmd_vel'...
[INFO] [...] [velocity_subscriber]: [ROBOT SPEED] Linear: 0.52 m/s | Angular: 0.30 rad/s (Sample #1)
```

#### Terminal 2 — Option B: Run Velocity Subscriber (C++)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_topics velocity_subscriber_cpp
```
*What this runs:* Subscribes to `/robot/cmd_vel` in C++ and logs each received velocity command sample.

*Expected Output:*
```text
[INFO] [...] [velocity_subscriber_cpp]: VelocitySubscriber (C++) waiting for commands on '/robot/cmd_vel'...
[INFO] [...] [velocity_subscriber_cpp]: [ROBOT SPEED C++] Linear: 0.52 m/s | Angular: 0.30 rad/s (Sample #1)
```

#### Terminal 3 — Echo Topic Messages
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 topic echo /robot/cmd_vel
```
*What this checks:* Inspects live raw `geometry_msgs/msg/Twist` messages flowing over `/robot/cmd_vel` directly from the CLI. Press `Ctrl+C` to stop.

*Expected Output:*
```text
linear:
  x: 0.6566653819254967
  y: 0.0
  z: 0.0
angular:
  x: 0.0
  y: 0.0
  z: 0.18648299048119932
---
```

---

<a id="lesson-03--services--clients-ros2_learning_services"></a>
### Lesson 03 — Services & Clients (`ros2_learning_services`)

* **Package Directory:** [`ros2_learning_services/`](ros2_learning_services/)
* **Dedicated In-Depth Lesson Guide:** [`ros2_learning_services/README.md`](ros2_learning_services/README.md)
* **Source Code Files:**
  * Python Services: [`ros2_learning_services/ros2_learning_services/robot_mode_service.py`](ros2_learning_services/ros2_learning_services/robot_mode_service.py), [`calculator_server.py`](ros2_learning_services/ros2_learning_services/calculator_server.py)
  * Python Clients: [`ros2_learning_services/ros2_learning_services/robot_mode_client.py`](ros2_learning_services/ros2_learning_services/robot_mode_client.py), [`calculator_client.py`](ros2_learning_services/ros2_learning_services/calculator_client.py)
  * C++ Services: [`ros2_learning_services/src/robot_mode_service.cpp`](ros2_learning_services/src/robot_mode_service.cpp), [`calculator_server.cpp`](ros2_learning_services/src/calculator_server.cpp)
  * C++ Clients: [`ros2_learning_services/src/robot_mode_client.cpp`](ros2_learning_services/src/robot_mode_client.cpp), [`calculator_client.cpp`](ros2_learning_services/src/calculator_client.cpp)
* **Service Specifications:**
  * Mode Service: `/robot/set_run_mode` (`example_interfaces/srv/SetBool`)
  * Calculator Service: `/add_two_ints` (`example_interfaces/srv/AddTwoInts`)

> [!IMPORTANT]
> **Multi-Terminal Dependency & State Machine Persistence**
>
> You must keep **Terminal 1** (`robot_mode_service` or `robot_mode_service_cpp`) actively running before running client or service call commands. If Terminal 1 is not running, lookups will hang with `waiting for service to become available...`. Both `/robot/set_run_mode` and `/robot/set_mode` are valid endpoints in Lesson 03. Always issue `reset` between consecutive test runs to return from `STOPPED` to `IDLE`.

#### Terminal 1 — Option A: Start Robot Mode Service (Python)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_services robot_mode_service
```
*What this runs:* Starts the Python state-machine service server in `[IDLE]` and advertises `/robot/set_run_mode`, `/robot/pause_mode`, `/robot/resume_mode`, and `/robot/reset_mode`.

*Expected Output:*
```text
[INFO] [...] [robot_mode_service]: RobotModeServer initialized. Current state: [IDLE]
[INFO] [...] [robot_mode_service]: Services available: /robot/set_run_mode, /robot/pause_mode, /robot/resume_mode, /robot/reset_mode
```

#### Terminal 1 — Option B: Start Robot Mode Service (C++)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_services robot_mode_service_cpp
```
*What this runs:* Starts the C++ state-machine service server in `[IDLE]` (run either Option A or Option B).

*Expected Output:*
```text
[INFO] [...] [robot_mode_service_cpp]: RobotModeServer (C++) initialized. Current state: [IDLE]
```

#### Terminal 2 — Option A: Send Mode Transition via Python Client
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_services robot_mode_client start
```
*What this runs:* Sends a `start` request from the Python client to transition the server in Terminal 1 from `IDLE` to `RUNNING`.

*Expected Output:*
```text
[INFO] [...] [robot_mode_client]: [SUCCESS] Response: Transition successful. State is now [RUNNING].
```

#### Terminal 2 — Option B: Send Mode Transition via C++ Client *(run Option A `start` first so the robot is `RUNNING`)*
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_services robot_mode_client_cpp pause
```
*What this runs:* Sends a `pause` request from the C++ client while the server is in `RUNNING`, transitioning it to `PAUSED`.

*Expected Output:*
```text
[INFO] [...] [robot_mode_client_cpp]: Sending command (C++): PAUSE
[INFO] [...] [robot_mode_client_cpp]: [RESPONSE] Success: True | Message: Robot mission PAUSED.
```

#### Terminal 3 — Step A: List Active Services
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 service list
```
*What this checks:* Lists every active ROS 2 service endpoint advertised by the running mode server.

*Expected Output:*
```text
/robot/pause_mode
/robot/reset_mode
/robot/resume_mode
/robot/set_mode
/robot/set_run_mode
...
```

#### Terminal 3 — Step B: Option 1 — Call Run Mode Service via CLI
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 service call /robot/set_run_mode example_interfaces/srv/SetBool "{data: true}"
```
*What this runs:* Calls `/robot/set_run_mode` directly from the CLI to transition the robot into `RUNNING` (if currently `IDLE` or `PAUSED`).

*Expected Output:*
```text
requester: making request: example_interfaces.srv.SetBool_Request(data=True)

response:
example_interfaces.srv.SetBool_Response(success=True, message='Transition successful. State is now [RUNNING].')
```

#### Terminal 3 — Step B: Option 2 — Call Mode Alias Service via CLI
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 service call /robot/set_mode example_interfaces/srv/SetBool "{data: true}"
```
*What this runs:* Calls the `/robot/set_mode` alias service; if the robot is already `RUNNING` from Step B Option 1, the server defensively rejects the redundant transition.

*Expected Output:* Returns `success=True` when transitioning from `IDLE`/`PAUSED`, or defensive rejection if already `RUNNING`:
```text
requester: making request: example_interfaces.srv.SetBool_Request(data=True)

response:
example_interfaces.srv.SetBool_Response(success=False, message='Robot is already in [RUNNING] state.')
```

#### Additional: AddTwoInts Calculator Service (Python & C++)

##### Terminal 1 — Option A: Run Calculator Server (Python)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_services calculator_server
```
*What this runs:* Starts the Python `/add_two_ints` service server and waits for integer addition requests.

*Expected Output:*
```text
[INFO] [...] [calculator_server]: Calculator Service Server ready on service 'add_two_ints'.
```

##### Terminal 1 — Option B: Run Calculator Server (C++)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_services calculator_server_cpp
```
*What this runs:* Starts the C++ `/add_two_ints` service server (run either Option A or Option B).

*Expected Output:*
```text
[INFO] [...] [calculator_server_cpp]: Calculator Service Server (C++) ready on 'add_two_ints'.
```

##### Terminal 2 — Option A: Call Calculator Client (Python)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_services calculator_client 20 22
```
*What this runs:* Sends `a=20, b=22` to `/add_two_ints` from Python and prints the returned sum.

*Expected Output:*
```text
[INFO] [...] [calculator_client]: Sending request: 20 + 22...
[INFO] [...] [calculator_client]: Response Received: 20 + 22 = 42
```

##### Terminal 2 — Option B: Call Calculator Client (C++)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_services calculator_client_cpp 20 22
```
*What this runs:* Sends `a=20, b=22` to `/add_two_ints` from C++ and prints the returned sum.

*Expected Output:*
```text
[INFO] [...] [calculator_client_cpp]: Calculator Client (C++) waiting for 'add_two_ints' service...
[INFO] [...] [calculator_client_cpp]: Sending request (C++): a=20, b=22
[INFO] [...] [calculator_client_cpp]: Received response (C++): Sum = 42
```

##### Terminal 3 — Call Calculator Directly via CLI
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 service call /add_two_ints example_interfaces/srv/AddTwoInts "{a: 15, b: 27}"
```
*What this runs:* Invokes `/add_two_ints` directly from the ROS 2 CLI with `a: 15` and `b: 27`.

*Expected Output:*
```text
requester: making request: example_interfaces.srv.AddTwoInts_Request(a=15, b=27)

response:
example_interfaces.srv.AddTwoInts_Response(sum=42)
```

---

<a id="lesson-04--actions--distance-navigation-ros2_learning_actions"></a>
### Lesson 04 — Actions & Distance Navigation (`ros2_learning_actions`)

* **Package Directory:** [`ros2_learning_actions/`](ros2_learning_actions/)
* **Dedicated In-Depth Lesson Guide:** [`ros2_learning_actions/README.md`](ros2_learning_actions/README.md)
* **Source Code Files:**
  * Python Action Server: [`ros2_learning_actions/ros2_learning_actions/move_distance_action_server.py`](ros2_learning_actions/ros2_learning_actions/move_distance_action_server.py)
  * Python Action Client: [`ros2_learning_actions/ros2_learning_actions/move_distance_action_client.py`](ros2_learning_actions/ros2_learning_actions/move_distance_action_client.py)
  * C++ Action Server: [`ros2_learning_actions/src/move_distance_action_server.cpp`](ros2_learning_actions/src/move_distance_action_server.cpp)
  * C++ Action Client: [`ros2_learning_actions/src/move_distance_action_client.cpp`](ros2_learning_actions/src/move_distance_action_client.cpp)
* **Action Specifications:**
  * Action Name: `/move_distance` | Type: `ros2_learning_interfaces/action/MoveDistance`
  * Features: Goal acceptance, preemptable execution, 10 Hz feedback loop, cancellation handling

> **Thread Management & Shutdown Architecture:**  
> The C++ server manages execution via an owned `std::thread execution_thread_` that is safely joined upon goal transitions and node destruction (no unmanaged detached threads). The Python action client signals goal completion via `self.is_done = True` rather than calling `rclpy.shutdown()` from within the callback, ensuring clean executor loop termination.

#### Terminal 1 — Option A: Start Action Server (Python)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_actions move_distance_action_server
```
*What this runs:* Starts the Python `/move_distance` action server and waits for navigation goals.

*Expected Output:*
```text
[INFO] [...] [move_distance_action_server]: Action Server 'move_distance' started (Python). Waiting for goals...
```

#### Terminal 1 — Option B: Start Action Server (C++)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_actions move_distance_action_server_cpp
```
*What this runs:* Starts the C++ `/move_distance` action server (run either Option A or Option B).

*Expected Output:*
```text
[INFO] [...] [move_distance_action_server]: Action Server 'move_distance' started (C++). Waiting for goals...
```

#### Terminal 2 — Option A: Send Goal via Python Client
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_actions move_distance_action_client 2.0 0.5
```
*What this runs:* Sends a `2.0 m` target at `0.5 m/s` from Python, prints live distance feedback, and logs the final result.

*Expected Output:*
```text
[INFO] [...] [move_distance_action_client]: Waiting for action server 'move_distance'...
[INFO] [...] [move_distance_action_client]: Sending goal: 2.0 m at 0.5 m/s
[INFO] [...] [move_distance_action_client]: Goal ACCEPTED by server, awaiting result...
[INFO] [...] [move_distance_action_client]: [CLIENT FEEDBACK] Current Distance: 0.12 m (6.2%)
...
[INFO] [...] [move_distance_action_client]: [CLIENT FEEDBACK] Current Distance: 2.00 m (100.0%)
[INFO] [...] [move_distance_action_client]: Goal Finished with status code: 4
[INFO] [...] [move_distance_action_client]: Success: True
[INFO] [...] [move_distance_action_client]: Total Distance: 2.00 m
```

#### Terminal 2 — Option B: Send Goal via C++ Client
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_actions move_distance_action_client_cpp 2.0 0.5
```
*What this runs:* Sends a `2.0 m` target at `0.5 m/s` from C++, prints live distance feedback, and logs the final result.

*Expected Output:*
```text
[INFO] [...] [move_distance_action_client]: Sending goal: 2.00 m at 0.50 m/s
[INFO] [...] [move_distance_action_client]: Goal ACCEPTED by server, awaiting result...
[INFO] [...] [move_distance_action_client]: [CLIENT FEEDBACK] Current Distance: 0.12 m (6.2%)
...
[INFO] [...] [move_distance_action_client]: [CLIENT FEEDBACK] Current Distance: 2.00 m (100.0%)
[INFO] [...] [move_distance_action_client]: Goal Finished with status code: 4
[INFO] [...] [move_distance_action_client]: Success: true
[INFO] [...] [move_distance_action_client]: Total Distance: 2.00 m
```

#### Terminal 3 — Step A: List Active Actions
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 action list
```
*What this checks:* Lists every active ROS 2 action namespace currently advertised on the graph.

*Expected Output:*
```text
/move_distance
```

#### Terminal 3 — Step B: Inspect Action Goal Details
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 action info /move_distance
```
*What this checks:* Shows the number of active action servers and clients attached to `/move_distance`.

*Expected Output:*
```text
Action: /move_distance
Action clients: 0
Action servers: 1
    /move_distance_action_server
```

---

<a id="lesson-05--dynamic-parameters-ros2_learning_parameters"></a>
### Lesson 05 — Dynamic Parameters (`ros2_learning_parameters`)

* **Package Directory:** [`ros2_learning_parameters/`](ros2_learning_parameters/)
* **Dedicated In-Depth Lesson Guide:** [`ros2_learning_parameters/README.md`](ros2_learning_parameters/README.md)
* **Source Code Files:**
  * Python Node: [`ros2_learning_parameters/ros2_learning_parameters/configurable_robot_node.py`](ros2_learning_parameters/ros2_learning_parameters/configurable_robot_node.py)
  * C++ Node: [`ros2_learning_parameters/src/configurable_robot_node.cpp`](ros2_learning_parameters/src/configurable_robot_node.cpp)
  * Config YAML: [`ros2_learning_parameters/config/robot_params.yaml`](ros2_learning_parameters/config/robot_params.yaml)
* **Parameter Specifications:**
  * Parameter: `max_speed` (Double, default: `1.0`, range: `0.1` to `3.0`)
  * Dynamic Callback: Validates parameter bounds and rejects illegal inputs at runtime

> [!IMPORTANT]
> **Node Graph Name vs. Binary Name**
>
> Both Python and C++ nodes register on the computation graph under the name **`/configurable_robot_node`**.
> Always use `/configurable_robot_node` in `ros2 param` commands (targeting `/configurable_robot_node_cpp` will return `Node not found`).

#### Terminal 1 — Option A: Start Configurable Robot Node (Python)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_parameters configurable_robot_node
```
*What this runs:* Starts the Python `/configurable_robot_node` with default parameters and logs operating status at 2.0 Hz.

*Expected Output:*
```text
[INFO] [...] [configurable_robot_node]: Configurable Robot Node started with parameters:
[INFO] [...] [configurable_robot_node]:   * robot_name  : apollo_rover
[INFO] [...] [configurable_robot_node]:   * max_speed   : 1.00 m/s
[INFO] [...] [configurable_robot_node]: [apollo_rover] Operating nominal: Max speed limit = 1.00 m/s @ 2.0 Hz
```

#### Terminal 1 — Option B: Start Configurable Robot Node (C++)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_parameters configurable_robot_node_cpp
```
*What this runs:* Starts the C++ `/configurable_robot_node` with identical parameters and validation callbacks (run either Option A or Option B).

*Expected Output:*
```text
[INFO] [...] [configurable_robot_node]: Configurable Robot Node started (C++):
[INFO] [...] [configurable_robot_node]:   * robot_name  : apollo_rover
[INFO] [...] [configurable_robot_node]:   * max_speed   : 1.00 m/s
[INFO] [...] [configurable_robot_node]: [apollo_rover] Operating nominal: Max speed limit = 1.00 m/s @ 2.0 Hz
```

#### Terminal 2 — Read Active Parameter (Python or C++ Node)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 param get /configurable_robot_node max_speed
```
*What this checks:* Queries the current runtime value of `max_speed` from `/configurable_robot_node`.

*Expected Output:*
```text
Double value is: 1.0
```

#### Terminal 3 — Dynamically Reconfigure Parameter (Python or C++ Node)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 param set /configurable_robot_node max_speed 2.5
```
*What this runs:* Updates `max_speed` to `2.5` m/s live; Terminal 1 immediately logs `Dynamically updated max_speed to 2.50 m/s`.

*Expected Output:*
```text
Set parameter successful
```

---

<a id="lesson-06--launch-orchestration-ros2_learning_launch"></a>
### Lesson 06 — Launch Orchestration (`ros2_learning_launch`)

* **Package Directory:** [`ros2_learning_launch/`](ros2_learning_launch/)
* **Dedicated In-Depth Lesson Guide:** [`ros2_learning_launch/README.md`](ros2_learning_launch/README.md)
* **Source Code Files:**
  * Python Nodes: [`ros2_learning_launch/ros2_learning_launch/sensor_publisher.py`](ros2_learning_launch/ros2_learning_launch/sensor_publisher.py), [`data_processor.py`](ros2_learning_launch/ros2_learning_launch/data_processor.py), [`system_monitor.py`](ros2_learning_launch/ros2_learning_launch/system_monitor.py)
  * C++ Nodes: [`ros2_learning_launch/src/sensor_publisher.cpp`](ros2_learning_launch/src/sensor_publisher.cpp), [`data_processor.cpp`](ros2_learning_launch/src/data_processor.cpp), [`system_monitor.cpp`](ros2_learning_launch/src/system_monitor.cpp)
  * Launch Files: [`ros2_learning_launch/launch/demo.launch.py`](ros2_learning_launch/launch/demo.launch.py), [`demo_cpp.launch.py`](ros2_learning_launch/launch/demo_cpp.launch.py)
* **Launch Architecture:**
  * Orchestrates `sensor_publisher`, `data_processor`, and `system_monitor` with arguments (`publish_rate:=4.0`)
  * Enforces `OnProcessExit` lifecycle shutdown event handlers

> **Launch System Lifecycle Note:**  
> `demo.launch.py` incorporates an `OnProcessExit` event handler on `sensor_publisher`. If the primary sensor publisher terminates or exits, the entire launch system triggers a coordinated shutdown of dependent processing and monitoring nodes.

#### Terminal 1 — Option A: Launch Multi-Node System (Python Launch)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 launch ros2_learning_launch demo.launch.py publish_rate:=4.0
```
*What this runs:* Launches the Python `sensor_publisher`, `data_processor`, and `system_monitor` nodes together with `publish_rate` set to `4.0 Hz`.

*Expected Output:*
```text
[INFO] [launch.user]: Launching Robot System: pioneer_bot
[sensor_publisher-1] [INFO] [...] [sensor_publisher]: SensorPublisher 'pioneer_bot' publishing on 'sensor/raw_data' at 4.0 Hz
[data_processor-2] [INFO] [...] [data_processor]: Processed: Raw=2.71 m | 5-pt Moving Average=2.71 m
[system_monitor-3] [INFO] [...] [system_monitor]: [MONITOR] Clearance safe: 2.71 m
```

#### Terminal 1 — Option B: Launch Multi-Node System (C++ Launch)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 launch ros2_learning_launch demo_cpp.launch.py publish_rate:=4.0
```
*What this runs:* Launches the C++ equivalents (`sensor_publisher_cpp`, `data_processor_cpp`, `system_monitor_cpp`) at `4.0 Hz` (run either Option A or Option B).

*Expected Output:*
```text
[INFO] [launch.user]: Launching C++ Robot System: pioneer_bot
[sensor_publisher_cpp-1] [INFO] [...] [sensor_publisher]: SensorPublisher 'pioneer_bot' (C++) publishing on 'sensor/raw_data' at 4.0 Hz
[data_processor_cpp-2] [INFO] [...] [data_processor]: Processed: Raw=3.66 m | 5-pt Moving Average=3.66 m
[system_monitor_cpp-3] [INFO] [...] [system_monitor]: [MONITOR] Clearance safe: 3.66 m
```

#### Terminal 2 — Monitor Filtered Stream
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 topic echo /sensor/filtered_data
```
*What this checks:* Streams the 5-point moving-average filtered float32 distance values published by `data_processor`. Press `Ctrl+C` to stop.

*Expected Output:*
```text
data: 2.069999933242798
---
```

#### Terminal 3 — Inspect Active Node Graph
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 node list
```
*What this checks:* Confirms all three launched pipeline nodes are registered on the active ROS 2 graph.

*Expected Output:*
```text
/data_processor
/sensor_publisher
/system_monitor
```

---

<a id="lesson-07--tf2-transforms--simplebot-urdf-sequential-verification"></a>
### Lesson 07 — TF2 Transforms & SimpleBot URDF (Sequential Verification)

* **Package Directory:** [`ros2_learning_tf2/`](ros2_learning_tf2/)
* **Dedicated In-Depth Lesson Guide:** [`ros2_learning_tf2/README.md`](ros2_learning_tf2/README.md)
* **Source Code & Models:**
  * Python Nodes: [`ros2_learning_tf2/ros2_learning_tf2/dynamic_frame_broadcaster.py`](ros2_learning_tf2/ros2_learning_tf2/dynamic_frame_broadcaster.py), [`sensor_coordinate_listener.py`](ros2_learning_tf2/ros2_learning_tf2/sensor_coordinate_listener.py)
  * C++ Nodes: [`ros2_learning_tf2/src/dynamic_frame_broadcaster.cpp`](ros2_learning_tf2/src/dynamic_frame_broadcaster.cpp), [`sensor_coordinate_listener.cpp`](ros2_learning_tf2/src/sensor_coordinate_listener.cpp)
  * URDF & RViz Config: [`ros2_learning_tf2/urdf/simplebot.urdf`](ros2_learning_tf2/urdf/simplebot.urdf), [`rviz/simplebot.rviz`](ros2_learning_tf2/rviz/simplebot.rviz)
  * Launch File: [`ros2_learning_tf2/launch/view_simplebot.launch.py`](ros2_learning_tf2/launch/view_simplebot.launch.py)
* **Coordinate Frames:**
  * `world` $\rightarrow$ `base_footprint` $\rightarrow$ `robot_base` $\rightarrow$ `laser_sensor` / `imu_link` / `camera_link` / `left_wheel` / `right_wheel`

> [!IMPORTANT]
> **Broadcaster & Listener Multi-Terminal Dependency**
>
> `tf2_echo` (Step 3) and `sensor_coordinate_listener` (Step 4) are **listeners** (consumers) and require active broadcasters to populate the TF tree.
> You **must keep Step 1 (Terminal 1) actively running** (`view_simplebot.launch.py`, which launches `robot_state_publisher`, `joint_state_publisher`, and `static_world_broadcaster`) before running the inspection commands in Terminals 2, 3, 4, and 5. If Terminal 1 is not running, lookups will fail with `Invalid frame ID "laser_sensor" - frame does not exist`.

The execution pipeline for Lesson 07 must follow this numbered sequential order:

#### 1. Step 1 (Terminal 1) — Option A: Launch SimpleBot Headless (No GUI)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 launch ros2_learning_tf2 view_simplebot.launch.py use_rviz:=false
```
*What this runs:* Starts `robot_state_publisher` (reads `simplebot.urdf`), `joint_state_publisher` (publishes wheel joint angles), and `static_world_broadcaster` (`world -> base_footprint`) without opening RViz2. Keep this terminal running for Steps 2–5.

*Expected Output:*
```text
[static_transform_publisher-3] [INFO] [...] [static_world_broadcaster]: Spinning until stopped - publishing transform
[static_transform_publisher-3] from 'world' to 'base_footprint'
[robot_state_publisher-1] [INFO] [...] [robot_state_publisher]: got segment base_footprint
[robot_state_publisher-1] [INFO] [...] [robot_state_publisher]: got segment camera_link
[robot_state_publisher-1] [INFO] [...] [robot_state_publisher]: got segment front_caster_wheel
[robot_state_publisher-1] [INFO] [...] [robot_state_publisher]: got segment imu_link
[robot_state_publisher-1] [INFO] [...] [robot_state_publisher]: got segment laser_sensor
[robot_state_publisher-1] [INFO] [...] [robot_state_publisher]: got segment left_wheel
[robot_state_publisher-1] [INFO] [...] [robot_state_publisher]: got segment rear_caster_wheel
[robot_state_publisher-1] [INFO] [...] [robot_state_publisher]: got segment right_wheel
[robot_state_publisher-1] [INFO] [...] [robot_state_publisher]: got segment robot_base
[joint_state_publisher-2] [INFO] [...] [joint_state_publisher]: Waiting for robot_description to be published on the robot_description topic...
```
> [!NOTE]
> **Normal Startup Log (`Waiting for robot_description...`)**
>
> Seeing `[joint_state_publisher]: Waiting for robot_description to be published on the robot_description topic...` is **normal startup behavior**, not an error. `joint_state_publisher` prints this once while waiting to receive the URDF from `robot_state_publisher`; verify it immediately with Step 2 below.

#### 1. Step 1 (Terminal 1) — Option B: Launch SimpleBot with 3D RViz2 GUI
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 launch ros2_learning_tf2 view_simplebot.launch.py use_rviz:=true
```
*What this runs:* Starts the same 3 robot nodes as Option A plus the 3D `rviz2` visualizer displaying SimpleBot's chassis, wheels, LiDAR, IMU, and camera frames.

*Expected Output:* Prints the same `got segment ...` and `[joint_state_publisher]: Waiting for robot_description...` startup logs as Option A (which is normal startup behavior) and opens the RViz2 3D SimpleBot window.

#### 2. Step 2 (Terminal 2) — Verify Wheel Joint States (`/joint_states`)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 topic echo /joint_states --once
```
*What this checks:* Captures one message from `/joint_states`. Receiving `left_wheel_joint` and `right_wheel_joint` confirms that `joint_state_publisher` received `robot_description` (proving the `Waiting for robot_description...` log is normal startup behavior) and is publishing wheel transforms for `robot_state_publisher`.

*Expected Output:*
```text
header:
  stamp:
    sec: ...
    nanosec: ...
  frame_id: ''
name:
- left_wheel_joint
- right_wheel_joint
position:
- 0.0
- 0.0
velocity: []
effort: []
---
```

#### 3. Step 3 (Terminal 3) — Verify Kinematic Tree Transforms (`tf2_echo`)

##### Substep A: World to Base Footprint (`world -> base_footprint`)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run tf2_ros tf2_echo world base_footprint
```
*What this checks:* Verifies the ground-plane projection frame published by `static_world_broadcaster` (`z = 0.0 m`). Press `Ctrl+C` to stop.

*Expected Output:*
```text
At time 0.0
- Translation: [0.000, 0.000, 0.000]
- Rotation: in Quaternion (xyzw) [0.000, 0.000, 0.000, 1.000]
- Rotation: in RPY (radian) [0.000, -0.000, 0.000]
```

##### Substep B: World to Robot Base (`world -> robot_base`)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run tf2_ros tf2_echo world robot_base
```
*What this checks:* Verifies the chained transform `world -> base_footprint -> robot_base`, placing the wheel-axle center `+0.080 m` above the floor. Press `Ctrl+C` to stop.

*Expected Output:*
```text
At time 0.0
- Translation: [0.000, 0.000, 0.080]
- Rotation: in Quaternion (xyzw) [0.000, 0.000, 0.000, 1.000]
- Rotation: in RPY (radian) [0.000, -0.000, 0.000]
```

##### Substep C: Robot Base to Centered LiDAR (`robot_base -> laser_sensor`)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run tf2_ros tf2_echo robot_base laser_sensor
```
*What this checks:* Verifies the centered 360-degree LiDAR turret mount (`x = 0.000 m`, `z = +0.080 m` above `robot_base`). Press `Ctrl+C` to stop.

*Expected Output:*
```text
At time 0.0
- Translation: [0.000, 0.000, 0.080]
- Rotation: in Quaternion (xyzw) [0.000, 0.000, 0.000, 1.000]
- Rotation: in RPY (radian) [0.000, -0.000, 0.000]
```

##### Substep D: Robot Base to Front-Deck IMU (`robot_base -> imu_link`)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run tf2_ros tf2_echo robot_base imu_link
```
*What this checks:* Verifies the front-deck IMU mounting transform (`x = +0.115 m`, `z = +0.080 m` above `robot_base`). Press `Ctrl+C` to stop.

*Expected Output:*
```text
At time 0.0
- Translation: [0.115, 0.000, 0.080]
- Rotation: in Quaternion (xyzw) [0.000, 0.000, 0.000, 1.000]
- Rotation: in RPY (radian) [0.000, -0.000, 0.000]
```

##### Substep E: Robot Base to Front Stereo Camera (`robot_base -> camera_link`)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run tf2_ros tf2_echo robot_base camera_link
```
*What this checks:* Verifies the front stereo camera transform (`x = +0.222 m`, `z = +0.062 m` above `robot_base`). Press `Ctrl+C` to stop.

*Expected Output:*
```text
At time 0.0
- Translation: [0.222, 0.000, 0.062]
- Rotation: in Quaternion (xyzw) [0.000, 0.000, 0.000, 1.000]
- Rotation: in RPY (radian) [0.000, -0.000, 0.000]
```

##### Substep F: World to Left Drive Wheel (`world -> left_wheel`)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run tf2_ros tf2_echo world left_wheel
```
*What this checks:* Verifies that `/joint_states` plus the URDF connect `left_wheel` to `world` at `[0.000, 0.166, 0.080]` (`right_wheel` is symmetric at `y = -0.166`). Press `Ctrl+C` to stop.

*Expected Output:*
```text
At time ...
- Translation: [0.000, 0.166, 0.080]
- Rotation: in Quaternion (xyzw) [0.000, 0.000, 0.000, 1.000]
- Rotation: in RPY (radian) [0.000, -0.000, 0.000]
```

#### 4. Step 4 (Terminal 4) — Run Sensor Coordinate Listener

> **TF2 Lookup Timeout Note:**  
> The coordinate listener queries lookups with a 0.2 s timeout (`timeout=Duration(seconds=0.2)` in Python / `tf2::durationFromSec(0.2)` in C++). This timeout prevents lookup exceptions on startup while broadcaster nodes populate initial coordinate transforms into the TF buffer.

##### Option A: Run Sensor Coordinate Listener (Python)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_tf2 sensor_coordinate_listener
```
*What this runs:* Starts the Python TF2 listener, resolving an obstacle `1.50 m` in front of SimpleBot's centered `laser_sensor` into `robot_base` and `world` frames every 1.0 s.

*Expected Output:*
```text
[INFO] [...] [sensor_coordinate_listener]: SensorCoordinateListener ready. Listening for 'world' <-> 'laser_sensor' transforms...
[INFO] [...] [sensor_coordinate_listener]: [COORDINATE RESOLUTION]
  * Detected Obstacle in 'laser_sensor' frame : (x=1.50 m, y=0.00 m)
  * Obstacle in 'robot_base' frame            : (x=1.50 m)
  * Laser Sensor origin in 'world' frame     : (x=0.00 m, y=0.00 m)
  -------------------------------------------------------
```

##### Option B: Run Sensor Coordinate Listener (C++)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_tf2 sensor_coordinate_listener_cpp
```
*What this runs:* Starts the C++ TF2 listener performing the identical `laser_sensor -> robot_base -> world` lookup every 1.0 s (run either Option A or Option B).

*Expected Output:*
```text
[INFO] [...] [sensor_coordinate_listener]: SensorCoordinateListener ready (C++). Listening for 'world' <-> 'laser_sensor' transforms...
[INFO] [...] [sensor_coordinate_listener]: [COORDINATE RESOLUTION]
  * Detected Obstacle in 'laser_sensor' frame : (x=1.50 m, y=0.00 m)
  * Obstacle in 'robot_base' frame            : (x=1.50 m)
  * Laser Sensor origin in 'world' frame     : (x=0.00 m, y=0.00 m)
  -------------------------------------------------------
```

#### 5. Step 5 (Terminal 5) — Step A: Generate TF2 Coordinate Tree Graph
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run tf2_tools view_frames
```
*What this runs:* Records 5 seconds of live `/tf` and `/tf_static` transforms from SimpleBot and generates a visual TF tree PDF (`frames_<timestamp>.pdf`) in your current working directory.

*Expected Output:*
```text
[INFO] [...] [view_frames]: Listening to tf data for 5.0 seconds...
[INFO] [...] [view_frames]: Generating graph in frames_....pdf file...
[INFO] [...] [view_frames]: Result:tf2_msgs.srv.FrameGraph_Response(frame_yaml="base_footprint: \n  parent: 'world'\n  ...\nrobot_base: \n  parent: 'base_footprint'\n  ...\ncamera_link: \n  parent: 'robot_base'\n  ...\nimu_link: \n  parent: 'robot_base'\n  ...\nlaser_sensor: \n  parent: 'robot_base'\n  ...\nleft_wheel: \n  parent: 'robot_base'\n  ...\nright_wheel: \n  parent: 'robot_base'\n  ...")
```

#### 5. Step 5 (Terminal 5) — Step B: View Generated Coordinate Tree Diagram
```bash
source ~/ros2_basics_ws/install/setup.bash
evince frames.pdf &
```
*What this runs:* Opens the generated TF tree PDF in the desktop document viewer (replace `frames.pdf` with the exact `frames_*.pdf` filename printed by `view_frames` if timestamped).

*Expected Output:* Opens the PDF viewer window displaying the `world -> base_footprint -> robot_base` tree and all child sensor and wheel links.

---

<a id="lesson-08--custom-interfaces-ros2_learning_interfaces"></a>
### Lesson 08 — Custom Interfaces (`ros2_learning_interfaces`)

* **Package Directory:** [`ros2_learning_interfaces/`](ros2_learning_interfaces/)
* **Dedicated In-Depth Lesson Guide:** [`ros2_learning_interfaces/README.md`](ros2_learning_interfaces/README.md)
* **Custom Interface Definitions:**
  * Message: [`ros2_learning_interfaces/msg/RobotStatus.msg`](ros2_learning_interfaces/msg/RobotStatus.msg)
  * Service: [`ros2_learning_interfaces/srv/SetRobotMode.srv`](ros2_learning_interfaces/srv/SetRobotMode.srv)
  * Actions: [`ros2_learning_interfaces/action/ExecuteTask.action`](ros2_learning_interfaces/action/ExecuteTask.action), [`MoveDistance.action`](ros2_learning_interfaces/action/MoveDistance.action)

#### Terminal 1 — Inspect Custom Message
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 interface show ros2_learning_interfaces/msg/RobotStatus
```
*What this checks:* Displays the compiled field definitions of the custom `RobotStatus` message interface.

*Expected Output:*
```text
string robot_name
float32 battery_percentage
string mode
bool emergency_stop
```

#### Terminal 2 — Inspect Custom Service
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 interface show ros2_learning_interfaces/srv/SetRobotMode
```
*What this checks:* Displays the request and response fields (`---` separator) of the custom `SetRobotMode` service interface.

*Expected Output:*
```text
string mode
---
bool success
string message
```

#### Terminal 3 — Inspect Custom Action
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 interface show ros2_learning_interfaces/action/ExecuteTask
```
*What this checks:* Displays the goal, result, and feedback sections of the custom `ExecuteTask` action interface.

*Expected Output:*
```text
string task_name
float32 duration
---
bool success
string message
---
float32 progress
```

---

<a id="lesson-09--managed-lifecycle-nodes-ros2_learning_lifecycle"></a>
### Lesson 09 — Managed Lifecycle Nodes (`ros2_learning_lifecycle`)

* **Package Directory:** [`ros2_learning_lifecycle/`](ros2_learning_lifecycle/)
* **Dedicated In-Depth Lesson Guide:** [`ros2_learning_lifecycle/README.md`](ros2_learning_lifecycle/README.md)
* **Source Code Files:**
  * Python Lifecycle Node: [`ros2_learning_lifecycle/ros2_learning_lifecycle/lifecycle_sensor_node.py`](ros2_learning_lifecycle/ros2_learning_lifecycle/lifecycle_sensor_node.py)
  * Python Lifecycle Manager: [`ros2_learning_lifecycle/ros2_learning_lifecycle/lifecycle_manager_node.py`](ros2_learning_lifecycle/ros2_learning_lifecycle/lifecycle_manager_node.py)
  * C++ Headers: [`ros2_learning_lifecycle/include/ros2_learning_lifecycle/lifecycle_sensor_node.hpp`](ros2_learning_lifecycle/include/ros2_learning_lifecycle/lifecycle_sensor_node.hpp), [`lifecycle_manager_node.hpp`](ros2_learning_lifecycle/include/ros2_learning_lifecycle/lifecycle_manager_node.hpp)
  * C++ Implementation: [`ros2_learning_lifecycle/src/lifecycle_sensor_node.cpp`](ros2_learning_lifecycle/src/lifecycle_sensor_node.cpp), [`lifecycle_manager_node.cpp`](ros2_learning_lifecycle/src/lifecycle_manager_node.cpp)
  * Solutions: See [`ros2_learning_lifecycle/solutions/README.md`](ros2_learning_lifecycle/solutions/README.md)
  * Launch Files: [`ros2_learning_lifecycle/launch/lifecycle_demo.launch.py`](ros2_learning_lifecycle/launch/lifecycle_demo.launch.py), [`lifecycle_cpp_demo.launch.py`](ros2_learning_lifecycle/launch/lifecycle_cpp_demo.launch.py)
* **Deterministic Lifecycle States:**
  * `unconfigured` $\xrightarrow{\text{configure}}$ `inactive` $\xrightarrow{\text{activate}}$ `active` $\xrightarrow{\text{deactivate}}$ `inactive` $\xrightarrow{\text{cleanup}}$ `unconfigured`

> **Note on Node Names:** Both the Python and C++ sensor executables register as `/lifecycle_sensor_node` in the ROS graph, allowing identical CLI transition commands to govern either implementation.

#### Terminal 1 — Option A: Start Unconfigured Lifecycle Node (Python)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_lifecycle lifecycle_sensor_node
```
*What this runs:* Starts the Python managed lifecycle sensor node in `[UNCONFIGURED]` (no sensor readings are published until configured and activated).

*Expected Output:*
```text
[INFO] [...] [lifecycle_sensor_node]: LifecycleSensorNode constructed. Current State: [UNCONFIGURED]
```

#### Terminal 1 — Option B: Start Unconfigured Lifecycle Node (C++)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_lifecycle lifecycle_sensor_node_cpp
```
*What this runs:* Starts the C++ managed lifecycle sensor node in `[UNCONFIGURED]` (run either Option A or Option B).

*Expected Output:*
```text
[INFO] [...] [lifecycle_sensor_node]: LifecycleSensorNode constructed. Current State: [UNCONFIGURED]
```

#### Terminal 2 — Echo Gated Sensor Topic
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 topic echo /lifecycle_sensor/readings
```
*What this checks:* Subscribes to `/lifecycle_sensor/readings` to verify that messages stream only while the node is `active`.

*Expected Output:* Shows `WARNING: topic [/lifecycle_sensor/readings] does not appear to be published yet` until Terminal 3 activates the node, then prints 1 Hz readings:
```text
data: 'Sensor Laser Scan Data #4 - Range: 2.85m'
---
```
> [!NOTE]
> **Expected Initial Warning**
>
> When you first run `ros2 topic echo`, ROS 2 will show `WARNING: topic [/lifecycle_sensor/readings] does not appear to be published yet`. This is expected because unconfigured lifecycle nodes do not publish. Once you run Step B & Step C in Terminal 3, messages will begin streaming!

#### Terminal 3 — Interactive CLI Lifecycle Transitions

##### Step A: Check Initial State
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 lifecycle get /lifecycle_sensor_node
```
*What this checks:* Queries the current FSM state of `/lifecycle_sensor_node` before triggering transitions.

*Expected Output:*
```text
unconfigured [1]
```

##### Step B: Trigger Configure Transition
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 lifecycle set /lifecycle_sensor_node configure
```
*What this runs:* Runs `on_configure()` on `/lifecycle_sensor_node`, moving it from `unconfigured` to `inactive`.

*Expected Output:*
```text
Transitioning successful
```

##### Step C: Trigger Activate Transition
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 lifecycle set /lifecycle_sensor_node activate
```
*What this runs:* Runs `on_activate()` so `/lifecycle_sensor_node` enters `active` and begins streaming 1 Hz sensor scans to Terminal 2.

*Expected Output:*
```text
Transitioning successful
```

##### Step D: Trigger Deactivate Transition
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 lifecycle set /lifecycle_sensor_node deactivate
```
*What this runs:* Runs `on_deactivate()`, returning `/lifecycle_sensor_node` to `inactive` and pausing `/lifecycle_sensor/readings` in Terminal 2.

*Expected Output:*
```text
Transitioning successful
```

##### Step E: Trigger Cleanup Transition
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 lifecycle set /lifecycle_sensor_node cleanup
```
*What this runs:* Runs `on_cleanup()`, releasing resources and resetting `/lifecycle_sensor_node` back to `unconfigured`.

*Expected Output:*
```text
Transitioning successful
```

#### Alternative: Programmatic Lifecycle Demonstration (Manager Node)

##### Terminal 1 — Option A: Run Sensor Node (Python)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_lifecycle lifecycle_sensor_node
```
*What this runs:* Starts the Python `/lifecycle_sensor_node` in `[UNCONFIGURED]` so the manager node can drive its state transitions automatically.

*Expected Output:*
```text
[INFO] [...] [lifecycle_sensor_node]: LifecycleSensorNode constructed. Current State: [UNCONFIGURED]
```

##### Terminal 1 — Option B: Run Sensor Node (C++)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_lifecycle lifecycle_sensor_node_cpp
```
*What this runs:* Starts the C++ `/lifecycle_sensor_node` in `[UNCONFIGURED]` (run either Option A or Option B).

*Expected Output:*
```text
[INFO] [...] [lifecycle_sensor_node]: LifecycleSensorNode constructed. Current State: [UNCONFIGURED]
```

##### Terminal 2 — Option A: Run Manager Supervisor (Python)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_lifecycle lifecycle_manager_node
```
*What this runs:* Runs the Python supervisor node that programmatically transitions `/lifecycle_sensor_node` through `configure -> activate -> deactivate -> cleanup`.

*Expected Output:*
```text
[INFO] [...] [lifecycle_manager_node]: Initial State: [unconfigured]
[INFO] [...] [lifecycle_manager_node]: Triggering transition 'CONFIGURE' (id=1)...
[INFO] [...] [lifecycle_manager_node]: [SUCCESS] Node 'lifecycle_sensor_node' is now [inactive].
[INFO] [...] [lifecycle_manager_node]: [SUCCESS] Node 'lifecycle_sensor_node' is now [active].
[INFO] [...] [lifecycle_manager_node]: [SUCCESS] Node 'lifecycle_sensor_node' is now [inactive].
[INFO] [...] [lifecycle_manager_node]: [SUCCESS] Node 'lifecycle_sensor_node' is now [unconfigured].
[INFO] [...] [lifecycle_manager_node]: Demo finished. Sensor reset to UNCONFIGURED.
```

##### Terminal 2 — Option B: Run Manager Supervisor (C++)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_lifecycle lifecycle_manager_node_cpp
```
*What this runs:* Runs the C++ supervisor node driving the same automated lifecycle sequence on `/lifecycle_sensor_node`.

*Expected Output:*
```text
[INFO] [...] [lifecycle_manager_node]: LifecycleManagerNode (C++) initialized targeting '/lifecycle_sensor_node'.
[INFO] [...] [lifecycle_manager_node]: Initial State: [unconfigured]
[INFO] [...] [lifecycle_manager_node]: [SUCCESS] Node 'lifecycle_sensor_node' is now [inactive].
[INFO] [...] [lifecycle_manager_node]: [SUCCESS] Node 'lifecycle_sensor_node' is now [active].
[INFO] [...] [lifecycle_manager_node]: [SUCCESS] Node 'lifecycle_sensor_node' is now [inactive].
[INFO] [...] [lifecycle_manager_node]: [SUCCESS] Node 'lifecycle_sensor_node' is now [unconfigured].
[INFO] [...] [lifecycle_manager_node]: Demo finished. Sensor reset to UNCONFIGURED.
```

---

<a id="lesson-10--capstone-delivery-robot-ros2_learning_capstone"></a>
### Lesson 10 — Capstone Delivery Robot (`ros2_learning_capstone`)

* **Package Directory:** [`ros2_learning_capstone/`](ros2_learning_capstone/)
* **Dedicated In-Depth Lesson Guide:** [`ros2_learning_capstone/README.md`](ros2_learning_capstone/README.md)
* **Source Code Files:**
  * Python Nodes: [`ros2_learning_capstone/ros2_learning_capstone/delivery_robot_node.py`](ros2_learning_capstone/ros2_learning_capstone/delivery_robot_node.py), [`mission_manager_node.py`](ros2_learning_capstone/ros2_learning_capstone/mission_manager_node.py), [`emergency_stop_client.py`](ros2_learning_capstone/ros2_learning_capstone/emergency_stop_client.py)
  * C++ Nodes: [`ros2_learning_capstone/src/delivery_robot_node.cpp`](ros2_learning_capstone/src/delivery_robot_node.cpp), [`mission_manager_node.cpp`](ros2_learning_capstone/src/mission_manager_node.cpp), [`emergency_stop_client.cpp`](ros2_learning_capstone/src/emergency_stop_client.cpp)
  * Launch Files: [`ros2_learning_capstone/launch/virtual_delivery_robot.launch.py`](ros2_learning_capstone/launch/virtual_delivery_robot.launch.py), [`virtual_delivery_robot_cpp.launch.py`](ros2_learning_capstone/launch/virtual_delivery_robot_cpp.launch.py)
* **Integrated Subsystems:**
  * Autonomous task dispatching, real-time `TRANSIENT_LOCAL` telemetry on `/robot/status`, and priority Emergency Stop system

#### Terminal 1 — Option A: Launch Delivery Robot & Mission Manager (Python)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 launch ros2_learning_capstone virtual_delivery_robot.launch.py movement_speed:=2.0
```
*What this runs:* Launches the Python `delivery_robot_node` and `mission_manager_node`, transitioning `delivery_bot_01` to `RUNNING` and dispatching a simulated delivery at `2.0 m/s`.

*Expected Output:*
```text
[INFO] [launch.user]: Starting Level 1 Capstone: Virtual Delivery Robot
[delivery_robot_node-1] [INFO] [...] [delivery_robot_node]: [ROBOT] Delivery Robot 'delivery_bot_01' online in mode [IDLE].
[mission_manager_node-2] [INFO] [...] [mission_manager_node]: [MISSION] Starting delivery
[delivery_robot_node-1] [INFO] [...] [delivery_robot_node]: [ROBOT] Mode set to [RUNNING].
[delivery_robot_node-1] [INFO] [...] [delivery_robot_node]: [ROBOT] Progress: 20%
```

#### Terminal 1 — Option B: Launch Delivery Robot & Mission Manager (C++)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 launch ros2_learning_capstone virtual_delivery_robot_cpp.launch.py movement_speed:=2.0
```
*What this runs:* Launches the C++ `delivery_robot_node_cpp` and `mission_manager_node_cpp` with the same autonomous delivery workflow (run either Option A or Option B).

*Expected Output:*
```text
[INFO] [launch.user]: Starting Level 1 Capstone (C++): Virtual Delivery Robot
[delivery_robot_node_cpp-1] [INFO] [...] [delivery_robot_node]: [ROBOT] Delivery Robot 'delivery_bot_01' online in mode [IDLE].
[mission_manager_node_cpp-2] [INFO] [...] [mission_manager_node]: [MISSION] Starting delivery
[delivery_robot_node_cpp-1] [INFO] [...] [delivery_robot_node]: [ROBOT] Mode set to [RUNNING].
[delivery_robot_node_cpp-1] [INFO] [...] [delivery_robot_node]: [ROBOT] Progress: 20%
```

#### Terminal 2 — Monitor Real-Time Robot Telemetry
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 topic echo /robot/status
```
*What this checks:* Subscribes to `/robot/status` to inspect live `RobotStatus` telemetry (`robot_name`, `battery_percentage`, `mode`, `emergency_stop`). Press `Ctrl+C` to stop.

*Expected Output:*
```text
robot_name: delivery_bot_01
battery_percentage: 99.5999984741211
mode: RUNNING
emergency_stop: false
---
```
> **Telemetry QoS Durability Note:**  
> `/robot/status` is configured with `TRANSIENT_LOCAL` durability, `RELIABLE` reliability, and depth `1`. This allows late-joining subscriber terminals, dashboards, and single-shot introspection tools (`ros2 topic echo /robot/status --once`) to immediately capture the latest state of the robot upon connecting.

#### Terminal 3 — Option A: Trigger Emergency Stop (Python)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_capstone emergency_stop_client EMERGENCY_STOP
```
*What this runs:* Sends an `EMERGENCY_STOP` command from Python to halt `delivery_bot_01` and abort the active mission.

*Expected Output:*
```text
[ERROR] [...] [emergency_stop_client]: [E-STOP TRIGGERED] EMERGENCY STOP TRIGGERED! All motion disabled.
```

#### Terminal 3 — Option B: Trigger Emergency Stop (C++)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_capstone emergency_stop_client_cpp EMERGENCY_STOP
```
*What this runs:* Sends the same `EMERGENCY_STOP` request from the C++ client.

*Expected Output:*
```text
[ERROR] [...] [emergency_stop_client]: [E-STOP TRIGGERED] EMERGENCY STOP TRIGGERED! All motion disabled.
```

#### Terminal 3 — Option C: Clear Emergency Stop & Resume IDLE (Python)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_capstone emergency_stop_client RESET
```
*What this runs:* Clears the emergency stop interlock from Python and resets `delivery_bot_01` back to `IDLE`.

*Expected Output:*
```text
[INFO] [...] [emergency_stop_client]: [SUCCESS] System reset to IDLE.
```

#### Terminal 3 — Option D: Clear Emergency Stop & Resume IDLE (C++)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_capstone emergency_stop_client_cpp RESET
```
*What this runs:* Clears the emergency stop interlock from the C++ client and returns `delivery_bot_01` to `IDLE`.

*Expected Output:*
```text
[INFO] [...] [emergency_stop_client]: [SUCCESS] System reset to IDLE.
```

---

## 🤝 Author & Contact Information

**Rahul Ramasamy**  
- **GitHub:** [https://github.com/rahul-r-joshua](https://github.com/rahul-r-joshua)  
- **Portfolio:** [https://rahul-r-joshua.github.io/portfolio/](https://rahul-r-joshua.github.io/portfolio/)  
- **LinkedIn:** [https://www.linkedin.com/in/rahul-ramasamy-in/](https://www.linkedin.com/in/rahul-ramasamy-in/)  
- **Email:** rahul.r.joshua123@gmail.com  
