# Lesson 08: Custom ROS 2 Interfaces (Messages, Services & Actions)

**Author:** Rahul Ramasamy  
- **GitHub:** [https://github.com/rahul-r-joshua](https://github.com/rahul-r-joshua)  
- **Portfolio:** [https://rahul-r-joshua.github.io/portfolio/](https://rahul-r-joshua.github.io/portfolio/)  
- **LinkedIn:** [https://www.linkedin.com/in/rahul-ramasamy-in/](https://www.linkedin.com/in/rahul-ramasamy-in/)  
- **Email:** [rahul.r.joshua123@gmail.com](mailto:rahul.r.joshua123@gmail.com)  

<div align="center">
  <img src="../../assets/gifs/lesson08_custom_interfaces_hd.gif" alt="Lesson 08 Custom Interfaces Demonstration" width="100%"/>
</div>

---

## 🎯 Learning Objectives

By the end of this lesson, you will be able to:
1. Explain why custom interface packages must be built using the `ament_cmake` build type rather than `ament_python`.
2. Define custom ROS 2 messages (`.msg`), services (`.srv`), and actions (`.action`) using standard primitive types.
3. Configure `CMakeLists.txt` and `package.xml` with `rosidl_default_generators` and `action_msgs`.
4. Understand the topological build dependency rule: Why interface packages must be compiled and sourced before dependent packages can build.
5. Introspect generated interfaces from the CLI using `ros2 interface show`, `ros2 interface list`, and `ros2 interface package`.
6. Import and instantiate generated Python and C++ bindings in nodes and downstream systems.

---

## 🧠 Concepts

- **Interface Definition Language (IDL):** A language-neutral file specification (`.msg`, `.srv`, `.action`) converted by ROS 2 code generators into C++ headers (`.hpp`) and Python modules.
- **Topological Build Order:** In a workspace, packages that consume custom interfaces depend on the compiled artifact of the interface package. If interfaces are not built first, dependent packages fail to compile.
- **Message (`.msg`):** Single unidirectional data structure used by topics.
- **Service (`.srv`):** Two-part data structure separated by `---` (Request payload followed by Response payload).
- **Action (`.action`):** Three-part data structure separated by two `---` delimiters (Goal payload, Result payload, and Feedback payload).

---

## 🏗️ Architecture Diagrams

### 1. The ROS 2 Interface Generation Pipeline
```mermaid
flowchart TD
    IDL["Interface Definitions\n(.msg, .srv, .action)"] --> ROSIDL["rosidl_default_generators\n(Code Generator Pipeline)"]
    ROSIDL --> CPP["C++ Headers\n(.hpp in include/)"]
    ROSIDL --> PY["Python Modules\n(_ros2_learning_interfaces_s.ep.so)"]
    CPP --> NODES_CPP["C++ Packages\n(rclcpp)"]
    PY --> NODES_PY["Python Packages\n(rclpy)"]
```

---

## 🔍 Stage 1: Prerequisite Verification

Verify build generator dependencies:

```bash
source /opt/ros/humble/setup.bash
echo "ROS Distro: $ROS_DISTRO"
ros2 pkg list | grep -E "rosidl_default_generators|action_msgs"
```
*What this checks:* Confirms ROS 2 Humble is active and verifies that the interface code-generator (`rosidl_default_generators`) and action base types (`action_msgs`) are installed.

*Expected Output:* Prints your ROS distro name followed by the two required packages:
```text
ROS Distro: humble
action_msgs
rosidl_default_generators
```

---

## 📁 Stage 2: Package Creation & Directory Setup

> [!NOTE]
> **If You Copied `ros2_learning_interfaces` Earlier for Lesson 04**
>
> If you temporarily copied `ros2_learning_interfaces` from `src_backup/` during Lesson 04 (`ros2_learning_actions`), remove that temporary folder before recreating it from scratch here:
> ```bash
> rm -rf ~/ros2_basics_ws/src/ros2_learning_interfaces
> ```

Initialize package using `ament_cmake` in `~/ros2_basics_ws/src`:

```bash
source /opt/ros/humble/setup.bash
mkdir -p ~/ros2_basics_ws/src
cd ~/ros2_basics_ws/src
ros2 pkg create --build-type ament_cmake ros2_learning_interfaces --dependencies rosidl_default_generators action_msgs
```
*What this runs:* Creates the `ros2_learning_interfaces` package folder with `package.xml` and `CMakeLists.txt` pre-configured to generate custom messages, services, and actions.

*Expected Output:* Prints the package configuration summary and lists the newly created files:
```text
going to create a new package
package name: ros2_learning_interfaces
...
creating folder ./ros2_learning_interfaces
creating ./ros2_learning_interfaces/package.xml
creating ./ros2_learning_interfaces/CMakeLists.txt
```

Ensure all subdirectories exist:

```bash
cd ~/ros2_basics_ws/src/ros2_learning_interfaces
mkdir -p msg
mkdir -p srv
mkdir -p action
mkdir -p solutions
```

---

## ✍️ Stage 3: Step-by-Step File Creation (Source Files First)

Follow the beginner hands-on workflow: create all interface definitions first using `touch`, open with `gedit` (or your preferred editor), paste the complete code, and save. Package metadata (`package.xml` and `CMakeLists.txt`) is configured at the very end of this stage.

---

### Step 3.1: Robot Status Message (`msg/RobotStatus.msg`)
- **Purpose:** Telemetry message carrying robot identification, battery state of charge, operating mode, and safety interlock status.
- **Terminal:**
  ```bash
  cd ~/ros2_basics_ws/src/ros2_learning_interfaces/msg
  touch RobotStatus.msg
  gedit RobotStatus.msg &
  ```
- **File Content:**
  ```text
  # Author: Rahul Ramasamy
  # Email: rahul.r.joshua123@gmail.com
  # GitHub: https://github.com/rahul-r-joshua
  # Portfolio: https://rahul-r-joshua.github.io/portfolio/
  # Custom Robot Telemetry Message
  string robot_name
  float32 battery_percentage
  string mode
  bool emergency_stop
  ```

---

### Step 3.2: Set Robot Mode Service (`srv/SetRobotMode.srv`)
- **Purpose:** Two-part request/response service to command operating modes (e.g. `RUNNING`, `PAUSED`, `CHARGING`, `EMERGENCY_STOP`, `RESET`).
- **Terminal:**
  ```bash
  cd ~/ros2_basics_ws/src/ros2_learning_interfaces/srv
  touch SetRobotMode.srv
  gedit SetRobotMode.srv &
  ```
- **File Content:**
  ```text
  # Author: Rahul Ramasamy
  # Email: rahul.r.joshua123@gmail.com
  # GitHub: https://github.com/rahul-r-joshua
  # Portfolio: https://rahul-r-joshua.github.io/portfolio/
  # Custom Robot Mode Service
  string mode
  ---
  bool success
  string message
  ```

---

### Step 3.3: Execute Task Action (`action/ExecuteTask.action`)
- **Purpose:** Three-part goal/result/feedback action for long-running dispatch tasks with progress tracking.
- **Terminal:**
  ```bash
  cd ~/ros2_basics_ws/src/ros2_learning_interfaces/action
  touch ExecuteTask.action
  gedit ExecuteTask.action &
  ```
- **File Content:**
  ```text
  # Author: Rahul Ramasamy
  # Email: rahul.r.joshua123@gmail.com
  # GitHub: https://github.com/rahul-r-joshua
  # Portfolio: https://rahul-r-joshua.github.io/portfolio/
  # Custom Robot Task Action
  string task_name
  float32 duration
  ---
  bool success
  string message
  ---
  float32 progress
  ```

---

### Step 3.4: Move Distance Action (`action/MoveDistance.action`)
- **Purpose:** Three-part goal/result/feedback action for distance navigation with distance tracking and percentage feedback.
- **Terminal:**
  ```bash
  cd ~/ros2_basics_ws/src/ros2_learning_interfaces/action
  touch MoveDistance.action
  gedit MoveDistance.action &
  ```
- **File Content:**
  ```text
  # Author: Rahul Ramasamy
  # Email: rahul.r.joshua123@gmail.com
  # GitHub: https://github.com/rahul-r-joshua
  # Portfolio: https://rahul-r-joshua.github.io/portfolio/
  # Goal: Target distance to move (meters) and speed (m/s)
  float32 target_distance
  float32 speed
  ---
  # Result: Final completion status and actual distance covered
  bool success
  float32 total_distance
  string message
  ---
  # Feedback: Periodic progress reports during movement
  float32 current_distance
  float32 percent_complete
  ```

---

### Step 3.5: Package Metadata Configuration (Documented LAST!)

Now that all `.msg`, `.srv`, and `.action` files exist, configure the package build metadata.

#### 1. Package Manifest (`package.xml`)
- **Terminal:**
  ```bash
  cd ~/ros2_basics_ws/src/ros2_learning_interfaces
  touch package.xml
  gedit package.xml &
  ```
- **File Content:**
  ```xml
  <?xml version="1.0"?>
  <?xml-model href="http://download.ros.org/schema/package_format3.xsd" schematypens="http://www.w3.org/2001/XMLSchema"?>
  <!--
    Author: Rahul Ramasamy
    Email: rahul.r.joshua123@gmail.com
    GitHub: https://github.com/rahul-r-joshua
    Portfolio: https://rahul-r-joshua.github.io/portfolio/
  -->
  <package format="3">
    <name>ros2_learning_interfaces</name>
    <version>1.0.0</version>
    <description>Lesson 08: Custom ROS 2 Message, Service, and Action Definitions</description>
    <maintainer email="rahul.r.joshua123@gmail.com">Rahul Ramasamy</maintainer>
    <license>MIT</license>
    <author email="rahul.r.joshua123@gmail.com">Rahul Ramasamy</author>

    <buildtool_depend>ament_cmake</buildtool_depend>
    <build_depend>rosidl_default_generators</build_depend>
    <build_depend>action_msgs</build_depend>

    <depend>rclcpp</depend>
    <exec_depend>rosidl_default_runtime</exec_depend>
    <exec_depend>action_msgs</exec_depend>
    <exec_depend>rclpy</exec_depend>

    <member_of_group>rosidl_interface_packages</member_of_group>

    <export>
      <build_type>ament_cmake</build_type>
    </export>
  </package>
  ```

#### 2. CMake Build Configuration (`CMakeLists.txt`)
- **Terminal:**
  ```bash
  cd ~/ros2_basics_ws/src/ros2_learning_interfaces
  touch CMakeLists.txt
  gedit CMakeLists.txt &
  ```
- **File Content:**
  ```cmake
  # Author: Rahul Ramasamy
  # Email: rahul.r.joshua123@gmail.com
  # GitHub: https://github.com/rahul-r-joshua
  # Portfolio: https://rahul-r-joshua.github.io/portfolio/

  cmake_minimum_required(VERSION 3.8)
  project(ros2_learning_interfaces)

  if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    add_compile_options(-Wall -Wextra -Wpedantic)
  endif()

  find_package(ament_cmake REQUIRED)
  find_package(rosidl_default_generators REQUIRED)
  find_package(action_msgs REQUIRED)

  rosidl_generate_interfaces(${PROJECT_NAME}
    "msg/RobotStatus.msg"
    "srv/SetRobotMode.srv"
    "action/ExecuteTask.action"
    "action/MoveDistance.action"
    DEPENDENCIES action_msgs
  )

  # Optional / Challenge Solutions
  if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/solutions/battery_guard_node.py")
    install(PROGRAMS
      solutions/battery_guard_node.py
      DESTINATION lib/${PROJECT_NAME}
      RENAME battery_guard_node
    )
    install(PROGRAMS
      solutions/battery_guard_node.py
      DESTINATION lib/${PROJECT_NAME}
      RENAME battery_guard_node_py
    )
  endif()

  if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/solutions/battery_guard_node.cpp")
    find_package(rclcpp REQUIRED)
    add_executable(battery_guard_node_cpp solutions/battery_guard_node.cpp)
    rosidl_target_interfaces(battery_guard_node_cpp ${PROJECT_NAME} "rosidl_typesupport_cpp")
    target_include_directories(battery_guard_node_cpp PUBLIC
      $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
      $<INSTALL_INTERFACE:include>
    )
    ament_target_dependencies(battery_guard_node_cpp rclcpp)
    install(TARGETS battery_guard_node_cpp DESTINATION lib/${PROJECT_NAME})
    install(DIRECTORY include/ DESTINATION include)
  endif()

  ament_package()
  ```

---

## 🔨 Stage 4: Topological Build & Sourcing

> [!IMPORTANT]
> Because other packages (`ros2_learning_actions`, `ros2_learning_capstone`) import these interfaces, you MUST build `ros2_learning_interfaces` first, and source the resulting `install/setup.bash` before building dependent packages!

```bash
cd ~/ros2_basics_ws
source /opt/ros/humble/setup.bash
colcon build --packages-select ros2_learning_interfaces
source install/setup.bash
```

---

## ▶️ Stage 5: CLI Interface Introspection

After building and sourcing, use the ROS 2 CLI to inspect the newly generated types:

#### 1. Inspect the Message Definition
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 interface show ros2_learning_interfaces/msg/RobotStatus
```
*What this checks:* Prints the compiled layout of our custom `RobotStatus` topic message so you can verify every field name and data type (`string`, `float32`, `bool`).

*Expected Output:* Shows the exact `RobotStatus.msg` fields (including its header comments):
```text
# Author: Rahul Ramasamy
# Email: rahul.r.joshua123@gmail.com
# GitHub: https://github.com/rahul-r-joshua
# Portfolio: https://rahul-r-joshua.github.io/portfolio/
# Custom Robot Telemetry Message
string robot_name
float32 battery_percentage
string mode
bool emergency_stop
```

#### 2. Inspect the Service Definition
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 interface show ros2_learning_interfaces/srv/SetRobotMode
```
*What this checks:* Displays the two-part `SetRobotMode` service layout—what you send in the Request (above `---`) and what the robot replies with in the Response (below `---`).

*Expected Output:* Shows the exact `SetRobotMode.srv` definition (including its header comments):
```text
# Author: Rahul Ramasamy
# Email: rahul.r.joshua123@gmail.com
# GitHub: https://github.com/rahul-r-joshua
# Portfolio: https://rahul-r-joshua.github.io/portfolio/
# Custom Robot Mode Service
string mode
---
bool success
string message
```

#### 3. Inspect the Action Definitions

Inspect ExecuteTask:
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 interface show ros2_learning_interfaces/action/ExecuteTask
```
*What this checks:* Shows the three-part `ExecuteTask` action contract—the Goal (`task_name`, `duration`), the final Result (`success`, `message`), and live progress Feedback (`progress`).

*Expected Output:* Shows the exact `ExecuteTask.action` definition (including its header comments):
```text
# Author: Rahul Ramasamy
# Email: rahul.r.joshua123@gmail.com
# GitHub: https://github.com/rahul-r-joshua
# Portfolio: https://rahul-r-joshua.github.io/portfolio/
# Custom Robot Task Action
string task_name
float32 duration
---
bool success
string message
---
float32 progress
```

Inspect MoveDistance:
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 interface show ros2_learning_interfaces/action/MoveDistance
```
*What this checks:* Shows the three-part `MoveDistance` navigation action contract—target distance/speed (Goal), final distance/status (Result), and ongoing distance/percent feedback (Feedback).

*Expected Output:* Shows the exact `MoveDistance.action` definition (including its header comments):
```text
# Author: Rahul Ramasamy
# Email: rahul.r.joshua123@gmail.com
# GitHub: https://github.com/rahul-r-joshua
# Portfolio: https://rahul-r-joshua.github.io/portfolio/
# Goal: Target distance to move (meters) and speed (m/s)
float32 target_distance
float32 speed
---
# Result: Final completion status and actual distance covered
bool success
float32 total_distance
string message
---
# Feedback: Periodic progress reports during movement
float32 current_distance
float32 percent_complete
```

#### 4. List all types in the package
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 interface package ros2_learning_interfaces
```
*What this checks:* Lists every custom message, service, and action built inside `ros2_learning_interfaces` to confirm ROS 2 registered all four definitions.

*Expected Output:* Lists all four custom IDL definitions built from `msg/`, `srv/`, and `action/`:
```text
ros2_learning_interfaces/msg/RobotStatus
ros2_learning_interfaces/srv/SetRobotMode
ros2_learning_interfaces/action/MoveDistance
ros2_learning_interfaces/action/ExecuteTask
```

---

## ⚠️ Stage 6: Common Beginner Pitfalls & Troubleshooting

| Symptom | Cause | Solution |
| :--- | :--- | :--- |
| **`Interface definition file not found`** | Typo in filename in `CMakeLists.txt` | Ensure filenames in `rosidl_generate_interfaces` match `msg/`, `srv/`, `action/` exactly. |
| **`Unknown interface type` in python nodes** | Sourced environment before building interfaces | Run `source install/setup.bash` after building `ros2_learning_interfaces`. |
| **Capitalization error** | Interface names must be UpperCamelCase | Name files `RobotStatus.msg`, not `robot_status.msg`. |

---

## 💡 Practice Questions

Before checking the solutions, attempt these practice exercises independently:

### Question 1: Automated Low-Battery Mode Guard Node
Design a node (Python or C++) called `BatteryGuardNode` that consumes the custom interfaces created in this lesson:
1. Subscribes to `/robot/status` (`ros2_learning_interfaces/msg/RobotStatus`).
2. Monitors the battery percentage. If battery level drops to $\le 15.0\%$ and charging has not yet been requested, logs a warning.
3. Automatically triggers an asynchronous service call to `/robot/set_custom_mode` (`ros2_learning_interfaces/srv/SetRobotMode`) with `mode = "CHARGING"`.
4. Handles the service response asynchronously using a callback.

### Question 2: Verifying Interface Definitions with ROS 2 CLI
Without writing any node code, how do you verify:
1. That `ros2_learning_interfaces` is registered in the ROS 2 interface index?
2. The exact field layout and separation delimiters of `MoveDistance.action`?
3. What commands allow you to publish a synthetic test message on `/robot/status` to test downstream nodes?

> 💡 **Solutions & Run Commands:** See [solutions/README.md](solutions/README.md) for complete Python & C++ `BatteryGuardNode` code, build steps, and CLI verification commands.

---

## 🔄 Stage 7: Curriculum Flow: Transition to Lesson 09

```mermaid
flowchart LR
    L8["Lesson 08: Custom Interfaces\n(msg, srv, action Definitions)"] -->|Deterministic State Control| L9["Lesson 09: Lifecycle Nodes\n(Deterministic State Machines)"]
```

> **Why Lifecycle Nodes?** Standard unmanaged nodes start publishing and accessing hardware drivers immediately upon startup, causing race conditions in complex multi-node systems.
>
> In **Lesson 09**, you will learn **ROS 2 Managed Lifecycle Nodes**—enforcing deterministic state machines (`unconfigured`, `inactive`, `active`, `finalized`) across robot subsystems!

- ⬅️ **Previous Lesson:** [Lesson 07: SimpleBot URDF & TF2 Transforms](../ros2_learning_tf2/README.md)
- ➡️ **Next Lesson:** [Lesson 09: Managed Lifecycle Nodes](../ros2_learning_lifecycle/README.md)
