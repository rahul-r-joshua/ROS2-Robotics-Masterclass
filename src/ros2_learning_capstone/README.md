# Lesson 10: Virtual Delivery Robot Capstone Project (SimpleBot)

**Author:** Rahul Ramasamy  
- **GitHub:** [https://github.com/rahul-r-joshua](https://github.com/rahul-r-joshua)  
- **Portfolio:** [https://rahul-r-joshua.github.io/portfolio/](https://rahul-r-joshua.github.io/portfolio/)  
- **LinkedIn:** [https://www.linkedin.com/in/rahul-ramasamy-in/](https://www.linkedin.com/in/rahul-ramasamy-in/)  
- **Email:** [rahul.r.joshua123@gmail.com](mailto:rahul.r.joshua123@gmail.com)  

<div align="center">
  <img src="../../assets/gifs/lesson10_capstone_delivery_robot_hd.gif" alt="Lesson 10 Capstone Delivery Robot Demonstration" width="100%"/>
</div>

---

## 🌟 Level 1 Capstone Overview

Welcome to the **Level 1 Capstone Project**! In this lesson, you integrate every core ROS 2 concept learned across Lessons 01 through 09 into a complete autonomous delivery robot system: **The Virtual Delivery Robot (SimpleBot)**.

This is a pure architectural simulation running natively in standard Linux terminal sessions. No heavy physics simulators (Gazebo) or navigation stacks (Nav2) are required. All kinematics, mission transitions, telemetry streams, and emergency-stop safety interlocks are cleanly coordinated through standard ROS 2 primitives.

Full implementations are provided in both **Python** and **C++** within the same package.

---

## 🎯 Learning Objectives

By the end of this capstone, you will understand how production-grade robotic systems interconnect:
1. **Topics (`Publisher`):** Broadcast 2 Hz telemetry messages (`RobotStatus.msg`) containing battery levels, operating modes, and safety status.
2. **Services (`Service`):** Implement mode control and emergency stop interlocks (`SetRobotMode.srv`).
3. **Actions (`ActionServer`):** Execute long-running delivery tasks (`ExecuteTask.action`) with real-time percentage feedback and cooperative cancellation.
4. **Parameters:** Expose dynamic robot settings (`robot_name`, `movement_speed`, `battery_drain_rate`).
5. **Coordinate Transforms (TF2):** Dynamically broadcast spatial coordinates between the `world` and the robot frame (`delivery_bot_01`).
6. **Launch Files:** Orchestrate the entire multi-node architecture using launch files with runtime arguments.
7. **Defensive Safety & Emergency Recovery:** Master the safety recovery loop (`EMERGENCY_STOP` -> inspect -> `RESET` -> `RESUME`).

---

## 🏗️ Architecture Diagrams

### 1. Multi-Node Communication Graph
```text
                         [ Mission Manager Node ]
                                    |
       +----------------------------+----------------------------+
       | (Action Client)            | (Service Client)           | (Telemetry Subscriber)
       v                            v                            v
/robot/delivery_task         /robot/set_mode               /robot/status
(ExecuteTask.action)       (SetRobotMode.srv)            (RobotStatus.msg)
       ^                            ^                            ^
       | (Action Server)            | (Service Server)           | (Publisher @ 2 Hz)
       +----------------------------+----------------------------+
                                    |
                          [ Delivery Robot Node ]
                                    |
                    Dynamic TF2: [ world ] -> [ delivery_bot_01 ]
```

### 2. Mission Lifecycle & Emergency Stop Recovery
```mermaid
stateDiagram-v2
    [*] --> IDLE
    IDLE --> RUNNING: START (Mission Manager)
    RUNNING --> DELIVERING: Action Goal Dispatched
    DELIVERING --> RETURNING: Delivery Point Reached (100%)
    RETURNING --> IDLE: Returned to Base Dock

    DELIVERING --> EMERGENCY_STOP: E-STOP Triggered (Goal Aborted)
    RETURNING --> EMERGENCY_STOP: E-STOP Triggered (Goal Aborted)
    RUNNING --> EMERGENCY_STOP: E-STOP Triggered

    EMERGENCY_STOP --> IDLE: RESET (Safety Interlock Cleared)
    IDLE --> RUNNING: RESUME (Mission Resumes)
```

---

## 🔍 Stage 1: Prerequisite Verification

Verify your workspace and custom interface packages:

#### 1. Inspect Custom Message Interface:
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 interface show ros2_learning_interfaces/msg/RobotStatus
```
*What this checks:* Confirms the `RobotStatus` message from Lesson 08 is built and shows the telemetry fields (`robot_name`, `battery_percentage`, `mode`, `emergency_stop`).

*Expected Output:* Prints the exact `RobotStatus.msg` definition:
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

#### 2. Inspect Custom Service Interface:
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 interface show ros2_learning_interfaces/srv/SetRobotMode
```
*What this checks:* Confirms the `SetRobotMode` service is available and shows the Request (`mode`) and Response (`success`, `message`) fields.

*Expected Output:* Prints the exact `SetRobotMode.srv` definition:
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

#### 3. Inspect Custom Action Interface:
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 interface show ros2_learning_interfaces/action/ExecuteTask
```
*What this checks:* Confirms the `ExecuteTask` action is available and shows its Goal (`task_name`, `duration`), Result (`success`, `message`), and Feedback (`progress`).

*Expected Output:* Prints the exact `ExecuteTask.action` definition:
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

## 📁 Stage 2: Package Creation & Directory Setup

Initialize package using `ament_cmake` in `~/ros2_basics_ws/src`:

```bash
source /opt/ros/humble/setup.bash
cd ~/ros2_basics_ws/src
ros2 pkg create --build-type ament_cmake ros2_learning_capstone --dependencies rclcpp rclcpp_action rclpy geometry_msgs tf2_ros ros2_learning_interfaces
```
*What this runs:* Creates the `ros2_learning_capstone` package folder with `package.xml` and `CMakeLists.txt` pre-linked to `ros2_learning_interfaces`, actions, and TF2.

*Expected Output:* Prints the package configuration summary and lists the newly created files:
```text
going to create a new package
package name: ros2_learning_capstone
...
creating folder ./ros2_learning_capstone
creating ./ros2_learning_capstone/package.xml
creating ./ros2_learning_capstone/CMakeLists.txt
```

Ensure all package folders exist:

```bash
cd ~/ros2_basics_ws/src/ros2_learning_capstone
mkdir -p include/ros2_learning_capstone
mkdir -p launch
mkdir -p ros2_learning_capstone
mkdir -p src
mkdir -p solutions
```

### Target File Inventory
```
ros2_learning_capstone/
├── CMakeLists.txt
├── package.xml
├── README.md
├── launch/
│   ├── virtual_delivery_robot.launch.py
│   └── virtual_delivery_robot_cpp.launch.py
├── include/
│   └── ros2_learning_capstone/
│       ├── delivery_robot_node.hpp
│       ├── mission_manager_node.hpp
│       ├── emergency_stop_client.hpp
│       └── safety_watchdog_node.hpp
├── ros2_learning_capstone/
│   ├── __init__.py
│   ├── delivery_robot_node.py
│   ├── mission_manager_node.py
│   └── emergency_stop_client.py
├── src/
│   ├── delivery_robot_node.cpp
│   ├── mission_manager_node.cpp
│   └── emergency_stop_client.cpp
└── solutions/
    ├── README.md
    ├── safety_watchdog_node.py
    └── safety_watchdog_node.cpp
```

---

## ✍️ Stage 3: Step-by-Step File Creation (Source Files First)

Follow the beginner hands-on workflow: create all node source files and launch files first using `touch`, open with `gedit` (or your preferred editor), paste the complete code, and save. Package metadata (`package.xml` and `CMakeLists.txt`) is configured at the very end of this stage.

---

### Step 3.1: Python Package Init (`ros2_learning_capstone/__init__.py`)
- **Purpose:** Marks the directory as an importable Python module.
- **Terminal:**
  ```bash
  cd ~/ros2_basics_ws/src/ros2_learning_capstone
  touch ros2_learning_capstone/__init__.py
  ```
- **File Content:**
  ```python
  """
  Author: Rahul Ramasamy
  Email: rahul.r.joshua123@gmail.com
  GitHub: https://github.com/rahul-r-joshua
  Portfolio: https://rahul-r-joshua.github.io/portfolio/
  """
  ```

---

### Step 3.2: Python Delivery Robot Node (`ros2_learning_capstone/delivery_robot_node.py`)
- **Purpose:** Core simulated robot handling telemetry publishing, mode service, action server, dynamic TF2 broadcaster, and emergency stop.
- **Terminal:**
  ```bash
  cd ~/ros2_basics_ws/src/ros2_learning_capstone/ros2_learning_capstone
  touch delivery_robot_node.py
  chmod +x delivery_robot_node.py
  gedit delivery_robot_node.py &
  ```
- **File Content:**
  ```python
  #!/usr/bin/env python3
  """
  Lesson 10 Capstone: Virtual Delivery Robot
  Simulates an autonomous delivery robot:
  - Action Server: /robot/delivery_task (ExecuteTask.action)
  - Service Server: /robot/set_mode (SetRobotMode.srv)
  - Topic Publisher: /robot/status (RobotStatus.msg @ 2 Hz)
  - Dynamic TF2 Broadcaster: 'world' -> '<robot_name>'
  - Dynamic parameters: robot_name, movement_speed, battery_drain_rate

  Author: Rahul Ramasamy
  Email: rahul.r.joshua123@gmail.com
  GitHub: https://github.com/rahul-r-joshua
  Portfolio: https://rahul-r-joshua.github.io/portfolio/
  """

  import threading
  import time
  import rclpy
  from rclpy.executors import MultiThreadedExecutor, ExternalShutdownException
  from rclpy.node import Node
  from rclpy.action import ActionServer, CancelResponse, GoalResponse
  from rclpy.callback_groups import ReentrantCallbackGroup
  from rclpy.qos import QoSProfile, QoSDurabilityPolicy, QoSReliabilityPolicy
  from geometry_msgs.msg import TransformStamped
  from tf2_ros import TransformBroadcaster
  from ros2_learning_interfaces.msg import RobotStatus
  from ros2_learning_interfaces.srv import SetRobotMode
  from ros2_learning_interfaces.action import ExecuteTask


  class DeliveryRobotNode(Node):
      def __init__(self):
          super().__init__('delivery_robot_node')

          # 1. Declare configurable parameters
          self.declare_parameter('robot_name', 'delivery_bot_01')
          self.declare_parameter('movement_speed', 1.0)
          self.declare_parameter('battery_drain_rate', 0.2)

          self.robot_name = self.get_parameter('robot_name').value
          self.movement_speed = float(self.get_parameter('movement_speed').value)
          if self.movement_speed <= 0.0:
              self.get_logger().warn(f"Invalid movement_speed ({self.movement_speed}); falling back to 1.0.")
              self.movement_speed = 1.0
          self.battery_drain_rate = float(self.get_parameter('battery_drain_rate').value)

          # Robot internal state (synchronized across MultiThreadedExecutor callbacks)
          self._state_lock = threading.Lock()
          self.current_mode = 'IDLE'
          self.battery = 100.0
          self.emergency_stop = False
          self.current_x = 0.0

          # 2. Topic Publisher: RobotStatus (Transient Local QoS for late joiners)
          status_qos = QoSProfile(
              depth=1,
              durability=QoSDurabilityPolicy.TRANSIENT_LOCAL,
              reliability=QoSReliabilityPolicy.RELIABLE
          )
          self.status_pub = self.create_publisher(RobotStatus, '/robot/status', status_qos)
          self.status_timer = self.create_timer(0.5, self._publish_status)  # 2 Hz

          # 3. Service Server: SetRobotMode
          self.mode_srv = self.create_service(
              SetRobotMode,
              '/robot/set_mode',
              self._handle_mode_request,
              callback_group=ReentrantCallbackGroup()
          )

          # 4. Action Server: ExecuteTask
          self.action_server = ActionServer(
              self,
              ExecuteTask,
              '/robot/delivery_task',
              execute_callback=self._execute_task_callback,
              goal_callback=self._goal_callback,
              cancel_callback=self._cancel_callback,
              callback_group=ReentrantCallbackGroup()
          )

          # 5. TF2 Broadcaster
          self.tf_broadcaster = TransformBroadcaster(self)

          self.get_logger().info(f"[ROBOT] Delivery Robot '{self.robot_name}' online in mode [{self.current_mode}].")

      def _publish_status(self, drain_battery: bool = True):
          with self._state_lock:
              if drain_battery and not self.emergency_stop and self.battery > 0.0:
                  self.battery = max(0.0, self.battery - (self.battery_drain_rate * 0.5))

              msg = RobotStatus()
              msg.robot_name = self.robot_name
              msg.battery_percentage = round(self.battery, 1)
              msg.mode = self.current_mode
              msg.emergency_stop = self.emergency_stop
              x_val = round(self.current_x, 3)

          self.status_pub.publish(msg)

          # Broadcast TF2 transform 'world' -> robot frame
          t = TransformStamped()
          t.header.stamp = self.get_clock().now().to_msg()
          t.header.frame_id = 'world'
          t.child_frame_id = self.robot_name
          t.transform.translation.x = x_val
          t.transform.translation.y = 0.0
          t.transform.translation.z = 0.0
          t.transform.rotation.w = 1.0
          self.tf_broadcaster.sendTransform(t)

      def _handle_mode_request(self, req, resp):
          mode = req.mode.upper().strip()
          publish_now = False
          with self._state_lock:
              if mode == 'EMERGENCY_STOP':
                  self.emergency_stop = True
                  self.current_mode = 'EMERGENCY_STOP'
                  resp.success = True
                  resp.message = "EMERGENCY STOP TRIGGERED! All motion disabled."
                  self.get_logger().error(f"[ROBOT] {resp.message}")
                  publish_now = True
              elif mode == 'RESET':
                  self.emergency_stop = False
                  self.current_mode = 'IDLE'
                  resp.success = True
                  resp.message = "System reset to IDLE."
                  self.get_logger().info(f"[ROBOT] {resp.message}")
                  publish_now = True
              elif self.emergency_stop:
                  resp.success = False
                  resp.message = "Cannot change mode while EMERGENCY STOP is engaged. Send RESET first."
                  self.get_logger().warn(f"[ROBOT] {resp.message}")
              elif mode in ('IDLE', 'RUNNING', 'DELIVERING', 'RESUME'):
                  self.current_mode = 'RUNNING' if mode == 'RESUME' else mode
                  resp.success = True
                  resp.message = f"Mode set to [{self.current_mode}]."
                  self.get_logger().info(f"[ROBOT] {resp.message}")
                  publish_now = True
              else:
                  resp.success = False
                  resp.message = f"Unsupported mode: {mode}"
                  self.get_logger().warn(f"[ROBOT] {resp.message}")

          if publish_now:
              self._publish_status(drain_battery=False)
          return resp

      def _goal_callback(self, goal_request):
          with self._state_lock:
              estop = self.emergency_stop
          if estop:
              self.get_logger().error("[ROBOT] Rejected goal: Emergency Stop is active!")
              return GoalResponse.REJECT
          if goal_request.duration <= 0.0:
              return GoalResponse.REJECT
          return GoalResponse.ACCEPT

      def _cancel_callback(self, goal_handle):
          self.get_logger().warn("[ROBOT] Received mission cancellation request.")
          return CancelResponse.ACCEPT

      def _execute_task_callback(self, goal_handle):
          task_name = goal_handle.request.task_name
          duration = goal_handle.request.duration / self.movement_speed
          feedback = ExecuteTask.Feedback()
          result = ExecuteTask.Result()

          direction = 1.0 if "DELIVERY" in task_name.upper() else -1.0
          with self._state_lock:
              start_x = self.current_x
          target_x = 5.0 if direction > 0 else 0.0

          if direction > 0:
              self.get_logger().info("[ROBOT] Moving to delivery point")
          else:
              self.get_logger().info("[ROBOT] Returning to base dock")

          elapsed = 0.0
          step_dt = 0.25

          while elapsed < duration and rclpy.ok():
              # Check for cancellation or emergency stop
              with self._state_lock:
                  estop = self.emergency_stop
              if goal_handle.is_cancel_requested:
                  goal_handle.canceled()
                  result.success = False
                  result.message = "Mission task canceled by client."
                  self.get_logger().warn(f"[ROBOT] {result.message}")
                  return result
              elif estop:
                  goal_handle.abort()
                  result.success = False
                  result.message = "Mission task aborted due to Emergency Stop."
                  self.get_logger().warn(f"[ROBOT] {result.message}")
                  return result

              time.sleep(step_dt)
              elapsed = min(elapsed + step_dt, duration)
              progress_ratio = elapsed / duration
              with self._state_lock:
                  self.current_x = start_x + (target_x - start_x) * progress_ratio

              pct = round(progress_ratio * 100.0)
              feedback.progress = float(pct)
              goal_handle.publish_feedback(feedback)

              # Log clean milestones (20%, 40%, 60%, 80%, 100%)
              if pct % 20 == 0 or pct == 100:
                  self.get_logger().info(f"[ROBOT] Progress: {pct}%")

          with self._state_lock:
              estop = self.emergency_stop
          if goal_handle.is_cancel_requested:
              goal_handle.canceled()
              result.success = False
              result.message = "Mission task canceled by client."
              self.get_logger().warn(f"[ROBOT] {result.message}")
              return result
          if estop:
              goal_handle.abort()
              result.success = False
              result.message = "Mission task aborted due to Emergency Stop."
              self.get_logger().warn(f"[ROBOT] {result.message}")
              return result

          goal_handle.succeed()
          result.success = True
          result.message = f"Task '{task_name}' finished successfully."
          return result


  def main(args=None):
      rclpy.init(args=args)
      node = DeliveryRobotNode()
      executor = MultiThreadedExecutor()
      executor.add_node(node)
      try:
          executor.spin()
      except (KeyboardInterrupt, ExternalShutdownException):
          pass
      finally:
          try:
              node.destroy_node()
          except Exception:
              pass
          if rclpy.ok():
              rclpy.shutdown()


  if __name__ == '__main__':
      main()
  ```

---

### Step 3.3: Python Mission Manager Node (`ros2_learning_capstone/mission_manager_node.py`)
- **Purpose:** Coordinates the entire multi-stage delivery mission: `IDLE` -> `RUNNING` -> `DELIVERY` -> `RETURNING` -> `IDLE`.
- **Terminal:**
  ```bash
  cd ~/ros2_basics_ws/src/ros2_learning_capstone/ros2_learning_capstone
  touch mission_manager_node.py
  chmod +x mission_manager_node.py
  gedit mission_manager_node.py &
  ```
- **File Content:**
  ```python
  #!/usr/bin/env python3
  """
  Lesson 10 Capstone: Mission Manager Node
  Orchestrates delivery mission:
  IDLE -> START -> MOVE TO DELIVERY POINT -> DELIVER -> RETURN -> COMPLETE
  Monitors /robot/status and coordinates /robot/set_mode and /robot/delivery_task.

  Author: Rahul Ramasamy
  Email: rahul.r.joshua123@gmail.com
  GitHub: https://github.com/rahul-r-joshua
  Portfolio: https://rahul-r-joshua.github.io/portfolio/
  """

  import threading
  import time
  import rclpy
  from rclpy.executors import ExternalShutdownException, MultiThreadedExecutor
  from rclpy.node import Node
  from rclpy.action import ActionClient
  from rclpy.callback_groups import ReentrantCallbackGroup
  from rclpy.qos import QoSProfile, QoSDurabilityPolicy, QoSReliabilityPolicy
  from ros2_learning_interfaces.msg import RobotStatus
  from ros2_learning_interfaces.srv import SetRobotMode
  from ros2_learning_interfaces.action import ExecuteTask


  class MissionManagerNode(Node):
      def __init__(self):
          super().__init__('mission_manager_node')

          self.declare_parameter('auto_start', True)
          self.auto_start = self.get_parameter('auto_start').value

          self.cb_group = ReentrantCallbackGroup()

          # Telemetry subscriber (Transient Local QoS)
          status_qos = QoSProfile(
              depth=1,
              durability=QoSDurabilityPolicy.TRANSIENT_LOCAL,
              reliability=QoSReliabilityPolicy.RELIABLE
          )
          self.sub_status = self.create_subscription(
              RobotStatus,
              '/robot/status',
              self._status_callback,
              status_qos,
              callback_group=self.cb_group
          )

          # Mode service client
          self.cli_mode = self.create_client(
              SetRobotMode,
              '/robot/set_mode',
              callback_group=self.cb_group
          )

          # Delivery action client
          self.action_client = ActionClient(
              self,
              ExecuteTask,
              '/robot/delivery_task',
              callback_group=self.cb_group
          )

          self.last_status = None
          self._last_task_aborted_by_estop = False
          self.mission_started = False
          self._mission_thread = None
          self.get_logger().info("[MISSION] Mission Manager ready. Waiting for robot telemetry...")

          if self.auto_start:
              self.timer = self.create_timer(1.0, self._check_start_mission, callback_group=self.cb_group)

      def _status_callback(self, msg: RobotStatus):
          self.last_status = msg

      def _check_start_mission(self):
          if self.mission_started or self.last_status is None:
              return
          self.mission_started = True
          self.timer.cancel()
          self._mission_thread = threading.Thread(target=self._run_mission_sequence, daemon=True)
          self._mission_thread.start()

      def _wait_future(self, future, timeout_sec: float):
          done = threading.Event()
          future.add_done_callback(lambda _: done.set())
          if not done.wait(timeout=timeout_sec):
              return None
          try:
              return future.result()
          except Exception:
              return None

      def _wait_for_resume_if_estop(self) -> bool:
          if not self._last_task_aborted_by_estop and (
              self.last_status is None or not self.last_status.emergency_stop
          ):
              return False
          self.get_logger().warn("[MISSION] Interrupted by Emergency Stop. Waiting for RESET + RESUME (mode=RUNNING)...")
          while rclpy.ok():
              status = self.last_status
              if status is not None and not status.emergency_stop and status.mode == 'RUNNING':
                  self.get_logger().info("[MISSION] Emergency Stop cleared and RUNNING received. Resuming mission...")
                  return True
              time.sleep(0.25)
          return False

      def _run_mission_sequence(self):
          self.get_logger().info("[MISSION] Starting delivery")

          # 1. Set mode to RUNNING
          if not self._set_robot_mode('RUNNING'):
              self.get_logger().error("[MISSION] Failed to set RUNNING mode. Aborting mission.")
              return

          # 2. Command robot: MOVE TO DELIVERY POINT (retrying if resumed after E-Stop)
          while rclpy.ok():
              self.get_logger().info("[MISSION] Dispatching movement to customer delivery point...")
              if self._execute_task_blocking("MOVE_TO_DELIVERY_POINT", 5.0):
                  break
              if not self._wait_for_resume_if_estop():
                  self.get_logger().error("[MISSION] Delivery movement failed or was cancelled.")
                  return
          if not rclpy.ok():
              return

          # 3. Simulate package drop-off (DELIVER)
          self._set_robot_mode('DELIVERING')
          self.get_logger().info("[MISSION] Delivery complete")
          time.sleep(1.0)
          if not rclpy.ok():
              return

          # 4. Command robot: RETURN TO BASE (retrying if resumed after E-Stop)
          self._set_robot_mode('RUNNING')
          while rclpy.ok():
              self.get_logger().info("[MISSION] Returning to base")
              if self._execute_task_blocking("RETURN_TO_BASE", 5.0):
                  break
              if not self._wait_for_resume_if_estop():
                  self.get_logger().error("[MISSION] Return leg failed or was cancelled.")
                  return
          if not rclpy.ok():
              return

          # 5. Mission Accomplished
          self._set_robot_mode('IDLE')
          self.get_logger().info("==================================================")
          self.get_logger().info("[MISSION] COMPLETE - Robot safely docked at base!")
          self.get_logger().info("==================================================")

      def _set_robot_mode(self, mode: str) -> bool:
          if not self.cli_mode.wait_for_service(timeout_sec=3.0):
              return False
          req = SetRobotMode.Request()
          req.mode = mode
          res = self._wait_future(self.cli_mode.call_async(req), timeout_sec=5.0)
          return res.success if res is not None else False

      def _execute_task_blocking(self, task_name: str, duration: float) -> bool:
          self._last_task_aborted_by_estop = False
          if not self.action_client.wait_for_server(timeout_sec=5.0):
              return False

          goal = ExecuteTask.Goal()
          goal.task_name = task_name
          goal.duration = duration

          goal_handle = self._wait_future(self.action_client.send_goal_async(goal), timeout_sec=5.0)
          if goal_handle is None or not goal_handle.accepted:
              self._last_task_aborted_by_estop = bool(
                  self.last_status is not None and self.last_status.emergency_stop
              )
              return False

          result = self._wait_future(goal_handle.get_result_async(), timeout_sec=duration + 10.0)
          if result is None:
              return False
          if not result.result.success and "emergency stop" in result.result.message.lower():
              self._last_task_aborted_by_estop = True
          return bool(result.result.success)


  def main(args=None):
      rclpy.init(args=args)
      node = MissionManagerNode()
      executor = MultiThreadedExecutor()
      executor.add_node(node)
      try:
          executor.spin()
      except (KeyboardInterrupt, ExternalShutdownException):
          pass
      finally:
          try:
              node.destroy_node()
          except Exception:
              pass
          if rclpy.ok():
              rclpy.shutdown()


  if __name__ == '__main__':
      main()
  ```

---

### Step 3.4: Python Emergency Stop Client (`ros2_learning_capstone/emergency_stop_client.py`)
- **Purpose:** CLI client utility to send safety commands (`EMERGENCY_STOP`, `RESET`, `RESUME`) to `/robot/set_mode`.
- **Terminal:**
  ```bash
  cd ~/ros2_basics_ws/src/ros2_learning_capstone/ros2_learning_capstone
  touch emergency_stop_client.py
  chmod +x emergency_stop_client.py
  gedit emergency_stop_client.py &
  ```
- **File Content:**
  ```python
  #!/usr/bin/env python3
  """
  Lesson 10 Capstone: Emergency Stop & Recovery Client Utility
  Calls /robot/set_mode with EMERGENCY_STOP or RESET to manage robot safety.

  Author: Rahul Ramasamy
  Email: rahul.r.joshua123@gmail.com
  GitHub: https://github.com/rahul-r-joshua
  Portfolio: https://rahul-r-joshua.github.io/portfolio/
  """

  import sys
  import rclpy
  from rclpy.executors import ExternalShutdownException
  from rclpy.node import Node
  from rclpy.utilities import remove_ros_args
  from ros2_learning_interfaces.srv import SetRobotMode


  class EmergencyStopClient(Node):
      def __init__(self):
          super().__init__('emergency_stop_client')
          self.cli = self.create_client(SetRobotMode, '/robot/set_mode')

      def trigger(self, cmd: str = 'EMERGENCY_STOP'):
          if not self.cli.wait_for_service(timeout_sec=2.0):
              self.get_logger().error("Robot mode service /robot/set_mode not reachable!")
              return

          req = SetRobotMode.Request()
          req.mode = cmd
          future = self.cli.call_async(req)
          rclpy.spin_until_future_complete(self, future, timeout_sec=5.0)
          res = future.result() if future.done() else None
          if res and res.success:
              if cmd.upper() == 'EMERGENCY_STOP':
                  self.get_logger().error(f"[E-STOP TRIGGERED] {res.message}")
              else:
                  self.get_logger().info(f"[SUCCESS] {res.message}")
          else:
              self.get_logger().warn(f"[COMMAND REJECTED] {res.message if res else 'No response'}")


  def main(args=None):
      rclpy.init(args=args)
      client = EmergencyStopClient()
      cli_args = remove_ros_args(sys.argv)
      cmd = cli_args[1] if len(cli_args) > 1 else 'EMERGENCY_STOP'
      try:
          client.trigger(cmd)
      except (KeyboardInterrupt, ExternalShutdownException):
          pass
      finally:
          try:
              client.destroy_node()
          except Exception:
              pass
          if rclpy.ok():
              rclpy.shutdown()


  if __name__ == '__main__':
      main()
  ```

---

### Step 3.5: C++ Delivery Robot Node (`include/ros2_learning_capstone/delivery_robot_node.hpp` & `src/delivery_robot_node.cpp`)
- **Purpose:** Full C++ implementation of the delivery robot.

#### Header File (`include/ros2_learning_capstone/delivery_robot_node.hpp`)
- **Terminal:**
  ```bash
  cd ~/ros2_basics_ws/src/ros2_learning_capstone/include/ros2_learning_capstone
  touch delivery_robot_node.hpp
  gedit delivery_robot_node.hpp &
  ```
- **File Content:**
  ```cpp
  /**
   * Author: Rahul Ramasamy
   * Email: rahul.r.joshua123@gmail.com
   * GitHub: https://github.com/rahul-r-joshua
   * Portfolio: https://rahul-r-joshua.github.io/portfolio/
   */

  #pragma once

  #include <memory>
  #include <mutex>
  #include <string>
  #include <thread>

  #include "rclcpp/rclcpp.hpp"
  #include "rclcpp_action/rclcpp_action.hpp"
  #include "geometry_msgs/msg/transform_stamped.hpp"
  #include "tf2_ros/transform_broadcaster.h"
  #include "ros2_learning_interfaces/msg/robot_status.hpp"
  #include "ros2_learning_interfaces/srv/set_robot_mode.hpp"
  #include "ros2_learning_interfaces/action/execute_task.hpp"

  namespace ros2_learning_capstone
  {

  class DeliveryRobotNode : public rclcpp::Node
  {
  public:
    using ExecuteTask = ros2_learning_interfaces::action::ExecuteTask;
    using GoalHandleExecuteTask = rclcpp_action::ServerGoalHandle<ExecuteTask>;

    explicit DeliveryRobotNode(const rclcpp::NodeOptions & options = rclcpp::NodeOptions());
    ~DeliveryRobotNode() override;

  private:
    void publish_status();
    void publish_status_snapshot(bool drain_battery);
    void handle_mode_request(
      const std::shared_ptr<ros2_learning_interfaces::srv::SetRobotMode::Request> req,
      std::shared_ptr<ros2_learning_interfaces::srv::SetRobotMode::Response> resp);
    rclcpp_action::GoalResponse handle_goal(
      const rclcpp_action::GoalUUID & uuid,
      std::shared_ptr<const ExecuteTask::Goal> goal);
    rclcpp_action::CancelResponse handle_cancel(
      const std::shared_ptr<GoalHandleExecuteTask> goal_handle);
    void handle_accepted(const std::shared_ptr<GoalHandleExecuteTask> goal_handle);
    void execute_task(const std::shared_ptr<GoalHandleExecuteTask> goal_handle);

    std::string robot_name_;
    double movement_speed_;
    double battery_drain_rate_;

    std::mutex state_mutex_;
    std::mutex thread_mutex_;
    std::thread task_thread_;

    std::string current_mode_;
    double battery_;
    bool emergency_stop_;
    double current_x_;

    rclcpp::Publisher<ros2_learning_interfaces::msg::RobotStatus>::SharedPtr status_pub_;
    rclcpp::TimerBase::SharedPtr status_timer_;
    rclcpp::Service<ros2_learning_interfaces::srv::SetRobotMode>::SharedPtr mode_srv_;
    rclcpp_action::Server<ExecuteTask>::SharedPtr action_server_;
    std::unique_ptr<tf2_ros::TransformBroadcaster> tf_broadcaster_;
  };

  }  // namespace ros2_learning_capstone
  ```

#### Implementation File (`src/delivery_robot_node.cpp`)
- **Terminal:**
  ```bash
  cd ~/ros2_basics_ws/src/ros2_learning_capstone/src
  touch delivery_robot_node.cpp
  gedit delivery_robot_node.cpp &
  ```
- **File Content:**
  ```cpp
  /**
   * Lesson 10 Capstone: Virtual Delivery Robot (C++)
   * Simulates an autonomous delivery robot:
   * - Action Server: /robot/delivery_task (ExecuteTask.action)
   * - Service Server: /robot/set_mode (SetRobotMode.srv)
   * - Topic Publisher: /robot/status (RobotStatus.msg @ 2 Hz)
   * - Dynamic TF2 Broadcaster: 'world' -> '<robot_name>'
   * - Dynamic parameters: robot_name, movement_speed, battery_drain_rate
   *
   * Author: Rahul Ramasamy
   * Email: rahul.r.joshua123@gmail.com
   * GitHub: https://github.com/rahul-r-joshua
   * Portfolio: https://rahul-r-joshua.github.io/portfolio/
   */

  #include "ros2_learning_capstone/delivery_robot_node.hpp"

  #include <algorithm>
  #include <cctype>
  #include <chrono>
  #include <cmath>
  #include <memory>
  #include <string>
  #include <thread>

  using namespace std::chrono_literals;

  namespace ros2_learning_capstone
  {

  DeliveryRobotNode::DeliveryRobotNode(const rclcpp::NodeOptions & options)
  : Node("delivery_robot_node", options),
    current_mode_("IDLE"),
    battery_(100.0),
    emergency_stop_(false),
    current_x_(0.0)
  {
    // 1. Configurable parameters
    this->declare_parameter<std::string>("robot_name", "delivery_bot_01");
    this->declare_parameter<double>("movement_speed", 1.0);
    this->declare_parameter<double>("battery_drain_rate", 0.2);

    robot_name_ = this->get_parameter("robot_name").as_string();
    movement_speed_ = this->get_parameter("movement_speed").as_double();
    if (movement_speed_ <= 0.0) {
      RCLCPP_WARN(this->get_logger(), "Invalid movement_speed (%.2f); falling back to 1.0.", movement_speed_);
      movement_speed_ = 1.0;
    }
    battery_drain_rate_ = this->get_parameter("battery_drain_rate").as_double();

    // 2. Topic Publisher: RobotStatus @ 2 Hz (Transient Local QoS)
    rclcpp::QoS status_qos(1);
    status_qos.transient_local().reliable();
    status_pub_ = this->create_publisher<ros2_learning_interfaces::msg::RobotStatus>(
      "/robot/status", status_qos);
    status_timer_ = this->create_wall_timer(
      500ms, std::bind(&DeliveryRobotNode::publish_status, this));

    // 3. Service Server: SetRobotMode
    mode_srv_ = this->create_service<ros2_learning_interfaces::srv::SetRobotMode>(
      "/robot/set_mode",
      std::bind(&DeliveryRobotNode::handle_mode_request, this, std::placeholders::_1, std::placeholders::_2));

    // 4. Action Server: ExecuteTask
    action_server_ = rclcpp_action::create_server<ExecuteTask>(
      this,
      "/robot/delivery_task",
      std::bind(&DeliveryRobotNode::handle_goal, this, std::placeholders::_1, std::placeholders::_2),
      std::bind(&DeliveryRobotNode::handle_cancel, this, std::placeholders::_1),
      std::bind(&DeliveryRobotNode::handle_accepted, this, std::placeholders::_1));

    // 5. TF2 Broadcaster
    tf_broadcaster_ = std::make_unique<tf2_ros::TransformBroadcaster>(*this);

    RCLCPP_INFO(
      this->get_logger(),
      "[ROBOT] Delivery Robot '%s' online in mode [%s].",
      robot_name_.c_str(), current_mode_.c_str());
  }

  DeliveryRobotNode::~DeliveryRobotNode()
  {
    std::lock_guard<std::mutex> lock(thread_mutex_);
    if (task_thread_.joinable()) {
      task_thread_.join();
    }
  }

  void DeliveryRobotNode::publish_status()
  {
    publish_status_snapshot(true);
  }

  void DeliveryRobotNode::publish_status_snapshot(bool drain_battery)
  {
    auto msg = ros2_learning_interfaces::msg::RobotStatus();
    double x_val = 0.0;
    {
      std::lock_guard<std::mutex> lock(state_mutex_);
      if (drain_battery && !emergency_stop_ && battery_ > 0.0) {
        battery_ = std::max(0.0, battery_ - (battery_drain_rate_ * 0.5));
      }
      msg.robot_name = robot_name_;
      msg.battery_percentage = static_cast<float>(std::round(battery_ * 10.0) / 10.0);
      msg.mode = current_mode_;
      msg.emergency_stop = emergency_stop_;
      x_val = std::round(current_x_ * 1000.0) / 1000.0;
    }
    status_pub_->publish(msg);

    // Broadcast TF2 transform
    geometry_msgs::msg::TransformStamped t;
    t.header.stamp = this->get_clock()->now();
    t.header.frame_id = "world";
    t.child_frame_id = robot_name_;
    t.transform.translation.x = x_val;
    t.transform.translation.y = 0.0;
    t.transform.translation.z = 0.0;
    t.transform.rotation.w = 1.0;
    tf_broadcaster_->sendTransform(t);
  }

  void DeliveryRobotNode::handle_mode_request(
    const std::shared_ptr<ros2_learning_interfaces::srv::SetRobotMode::Request> req,
    std::shared_ptr<ros2_learning_interfaces::srv::SetRobotMode::Response> resp)
  {
    std::string mode = req->mode;
    auto first = mode.find_first_not_of(" \t\r\n");
    auto last = mode.find_last_not_of(" \t\r\n");
    mode = (first == std::string::npos) ? "" : mode.substr(first, last - first + 1);
    std::transform(mode.begin(), mode.end(), mode.begin(),
      [](unsigned char c) { return static_cast<char>(std::toupper(c)); });

    bool publish_now = false;
    {
      std::lock_guard<std::mutex> lock(state_mutex_);
      if (mode == "EMERGENCY_STOP") {
        emergency_stop_ = true;
        current_mode_ = "EMERGENCY_STOP";
        resp->success = true;
        resp->message = "EMERGENCY STOP TRIGGERED! All motion disabled.";
        RCLCPP_ERROR(this->get_logger(), "[ROBOT] %s", resp->message.c_str());
        publish_now = true;
      } else if (mode == "RESET") {
        emergency_stop_ = false;
        current_mode_ = "IDLE";
        resp->success = true;
        resp->message = "System reset to IDLE.";
        RCLCPP_INFO(this->get_logger(), "[ROBOT] %s", resp->message.c_str());
        publish_now = true;
      } else if (emergency_stop_) {
        resp->success = false;
        resp->message = "Cannot change mode while EMERGENCY STOP is engaged. Send RESET first.";
        RCLCPP_WARN(this->get_logger(), "[ROBOT] %s", resp->message.c_str());
      } else if (mode == "IDLE" || mode == "RUNNING" || mode == "DELIVERING" || mode == "RESUME") {
        current_mode_ = (mode == "RESUME") ? "RUNNING" : mode;
        resp->success = true;
        resp->message = "Mode set to [" + current_mode_ + "].";
        RCLCPP_INFO(this->get_logger(), "[ROBOT] %s", resp->message.c_str());
        publish_now = true;
      } else {
        resp->success = false;
        resp->message = "Unsupported mode: " + mode;
        RCLCPP_WARN(this->get_logger(), "[ROBOT] %s", resp->message.c_str());
      }
    }
    if (publish_now) {
      publish_status_snapshot(false);
    }
  }

  rclcpp_action::GoalResponse DeliveryRobotNode::handle_goal(
    const rclcpp_action::GoalUUID & /*uuid*/,
    std::shared_ptr<const ExecuteTask::Goal> goal)
  {
    std::lock_guard<std::mutex> lock(state_mutex_);
    if (emergency_stop_) {
      RCLCPP_ERROR(this->get_logger(), "[ROBOT] Rejected goal: Emergency Stop is active!");
      return rclcpp_action::GoalResponse::REJECT;
    }
    if (goal->duration <= 0.0f) {
      return rclcpp_action::GoalResponse::REJECT;
    }
    return rclcpp_action::GoalResponse::ACCEPT_AND_EXECUTE;
  }

  rclcpp_action::CancelResponse DeliveryRobotNode::handle_cancel(
    const std::shared_ptr<GoalHandleExecuteTask> /*goal_handle*/)
  {
    RCLCPP_WARN(this->get_logger(), "[ROBOT] Received mission cancellation request.");
    return rclcpp_action::CancelResponse::ACCEPT;
  }

  void DeliveryRobotNode::handle_accepted(const std::shared_ptr<GoalHandleExecuteTask> goal_handle)
  {
    std::lock_guard<std::mutex> lock(thread_mutex_);
    if (task_thread_.joinable()) {
      task_thread_.join();
    }
    task_thread_ = std::thread(&DeliveryRobotNode::execute_task, this, goal_handle);
  }

  void DeliveryRobotNode::execute_task(const std::shared_ptr<GoalHandleExecuteTask> goal_handle)
  {
    auto task_name = goal_handle->get_goal()->task_name;
    double duration = static_cast<double>(goal_handle->get_goal()->duration) / movement_speed_;
    auto feedback = std::make_shared<ExecuteTask::Feedback>();
    auto result = std::make_shared<ExecuteTask::Result>();

    std::string upper_task = task_name;
    std::transform(upper_task.begin(), upper_task.end(), upper_task.begin(),
      [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    bool is_delivery = (upper_task.find("DELIVERY") != std::string::npos);
    double direction = is_delivery ? 1.0 : -1.0;
    double start_x = 0.0;
    {
      std::lock_guard<std::mutex> lock(state_mutex_);
      start_x = current_x_;
    }
    double target_x = (direction > 0.0) ? 5.0 : 0.0;

    if (direction > 0.0) {
      RCLCPP_INFO(this->get_logger(), "[ROBOT] Moving to delivery point");
    } else {
      RCLCPP_INFO(this->get_logger(), "[ROBOT] Returning to base dock");
    }

    double elapsed = 0.0;
    double step_dt = 0.25;

    try {
      while (elapsed < duration && rclcpp::ok()) {
        bool estop = false;
        {
          std::lock_guard<std::mutex> lock(state_mutex_);
          estop = emergency_stop_;
        }
        if (estop) {
          result->success = false;
          result->message = "Mission task aborted due to Emergency Stop.";
          try {
            if (goal_handle->is_active()) {
              goal_handle->abort(result);
            }
          } catch (const std::exception & e) {
            RCLCPP_WARN(this->get_logger(), "[ROBOT] Exception during abort: %s", e.what());
          }
          RCLCPP_WARN(this->get_logger(), "[ROBOT] %s", result->message.c_str());
          return;
        }

        if (goal_handle->is_canceling()) {
          result->success = false;
          result->message = "Mission task canceled by client.";
          try {
            goal_handle->canceled(result);
          } catch (const std::exception & e) {
            RCLCPP_WARN(this->get_logger(), "[ROBOT] Exception during cancel: %s", e.what());
          }
          RCLCPP_WARN(this->get_logger(), "[ROBOT] %s", result->message.c_str());
          return;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(250));
        elapsed = std::min(elapsed + step_dt, duration);
        double progress_ratio = elapsed / duration;
        {
          std::lock_guard<std::mutex> lock(state_mutex_);
          current_x_ = start_x + (target_x - start_x) * progress_ratio;
        }

        int pct = static_cast<int>(std::round(progress_ratio * 100.0));
        feedback->progress = static_cast<float>(pct);
        try {
          if (goal_handle->is_active()) {
            goal_handle->publish_feedback(feedback);
          }
        } catch (const std::exception &) {}

        if (pct % 20 == 0 || pct == 100) {
          RCLCPP_INFO(this->get_logger(), "[ROBOT] Progress: %d%%", pct);
        }
      }

      bool estop = false;
      {
        std::lock_guard<std::mutex> lock(state_mutex_);
        estop = emergency_stop_;
      }
      if (estop) {
        result->success = false;
        result->message = "Mission task aborted due to Emergency Stop.";
        try {
          if (goal_handle->is_active()) {
            goal_handle->abort(result);
          }
        } catch (const std::exception &) {}
        return;
      }

      if (goal_handle->is_canceling()) {
        result->success = false;
        result->message = "Mission task canceled by client.";
        try {
          goal_handle->canceled(result);
        } catch (const std::exception &) {}
        return;
      }

      if (rclcpp::ok() && goal_handle->is_active()) {
        result->success = true;
        result->message = "Task '" + task_name + "' finished successfully.";
        try {
          goal_handle->succeed(result);
        } catch (const std::exception & e) {
          RCLCPP_WARN(this->get_logger(), "[ROBOT] Exception during succeed: %s", e.what());
        }
      }
    } catch (const std::exception & e) {
      RCLCPP_ERROR(this->get_logger(), "[ROBOT] Unhandled task execution exception: %s", e.what());
    }
  }

  }  // namespace ros2_learning_capstone

  int main(int argc, char ** argv)
  {
    rclcpp::init(argc, argv);
    auto node = std::make_shared<ros2_learning_capstone::DeliveryRobotNode>();
    rclcpp::executors::MultiThreadedExecutor executor;
    executor.add_node(node);
    executor.spin();
    rclcpp::shutdown();
    return 0;
  }
  ```

---

### Step 3.6: C++ Mission Manager Node (`include/ros2_learning_capstone/mission_manager_node.hpp` & `src/mission_manager_node.cpp`)
- **Purpose:** Full C++ implementation of the mission manager node.

#### Header File (`include/ros2_learning_capstone/mission_manager_node.hpp`)
- **Terminal:**
  ```bash
  cd ~/ros2_basics_ws/src/ros2_learning_capstone/include/ros2_learning_capstone
  touch mission_manager_node.hpp
  gedit mission_manager_node.hpp &
  ```
- **File Content:**
  ```cpp
  /**
   * Author: Rahul Ramasamy
   * Email: rahul.r.joshua123@gmail.com
   * GitHub: https://github.com/rahul-r-joshua
   * Portfolio: https://rahul-r-joshua.github.io/portfolio/
   */

  #pragma once

  #include <atomic>
  #include <memory>
  #include <mutex>
  #include <string>
  #include <thread>

  #include "rclcpp/rclcpp.hpp"
  #include "rclcpp_action/rclcpp_action.hpp"
  #include "ros2_learning_interfaces/msg/robot_status.hpp"
  #include "ros2_learning_interfaces/srv/set_robot_mode.hpp"
  #include "ros2_learning_interfaces/action/execute_task.hpp"

  namespace ros2_learning_capstone
  {

  class MissionManagerNode : public rclcpp::Node
  {
  public:
    using ExecuteTask = ros2_learning_interfaces::action::ExecuteTask;
    using GoalHandleExecuteTask = rclcpp_action::ClientGoalHandle<ExecuteTask>;

    explicit MissionManagerNode(const rclcpp::NodeOptions & options = rclcpp::NodeOptions());
    ~MissionManagerNode() override;

  private:
    void status_callback(const ros2_learning_interfaces::msg::RobotStatus::SharedPtr msg);
    void check_start_mission();
    bool set_robot_mode(const std::string & mode);
    bool execute_task_blocking(const std::string & task_name, float duration);
    bool wait_for_resume_if_estop();
    void run_mission_sequence();

    bool auto_start_;
    std::atomic<bool> mission_started_;
    std::atomic<bool> status_received_;
    std::mutex status_mutex_;
    bool last_estop_{false};
    bool last_task_aborted_by_estop_{false};
    std::string last_mode_{"IDLE"};
    std::thread mission_thread_;

    rclcpp::Subscription<ros2_learning_interfaces::msg::RobotStatus>::SharedPtr sub_status_;
    rclcpp::Client<ros2_learning_interfaces::srv::SetRobotMode>::SharedPtr cli_mode_;
    rclcpp_action::Client<ExecuteTask>::SharedPtr action_client_;
    rclcpp::TimerBase::SharedPtr timer_;
  };

  }  // namespace ros2_learning_capstone
  ```

#### Implementation File (`src/mission_manager_node.cpp`)
- **Terminal:**
  ```bash
  cd ~/ros2_basics_ws/src/ros2_learning_capstone/src
  touch mission_manager_node.cpp
  gedit mission_manager_node.cpp &
  ```
- **File Content:**
  ```cpp
  /**
   * Lesson 10 Capstone: Mission Manager Node (C++)
   * Orchestrates delivery mission:
   * IDLE -> START -> MOVE TO DELIVERY POINT -> DELIVER -> RETURN -> COMPLETE
   * Monitors /robot/status and coordinates /robot/set_mode and /robot/delivery_task.
   *
   * Author: Rahul Ramasamy
   * Email: rahul.r.joshua123@gmail.com
   * GitHub: https://github.com/rahul-r-joshua
   * Portfolio: https://rahul-r-joshua.github.io/portfolio/
   */

  #include "ros2_learning_capstone/mission_manager_node.hpp"

  #include <chrono>
  #include <memory>
  #include <string>
  #include <thread>

  using namespace std::chrono_literals;

  namespace ros2_learning_capstone
  {

  MissionManagerNode::MissionManagerNode(const rclcpp::NodeOptions & options)
  : Node("mission_manager_node", options), mission_started_(false), status_received_(false)
  {
    this->declare_parameter<bool>("auto_start", true);
    auto_start_ = this->get_parameter("auto_start").as_bool();

    rclcpp::QoS status_qos(1);
    status_qos.transient_local().reliable();
    sub_status_ = this->create_subscription<ros2_learning_interfaces::msg::RobotStatus>(
      "/robot/status", status_qos,
      std::bind(&MissionManagerNode::status_callback, this, std::placeholders::_1));

    cli_mode_ = this->create_client<ros2_learning_interfaces::srv::SetRobotMode>(
      "/robot/set_mode");

    action_client_ = rclcpp_action::create_client<ExecuteTask>(
      this, "/robot/delivery_task");

    RCLCPP_INFO(this->get_logger(), "[MISSION] Mission Manager ready (C++). Waiting for robot telemetry...");

    if (auto_start_) {
      timer_ = this->create_wall_timer(
        1s, std::bind(&MissionManagerNode::check_start_mission, this));
    }
  }

  MissionManagerNode::~MissionManagerNode()
  {
    if (mission_thread_.joinable()) {
      mission_thread_.join();
    }
  }

  void MissionManagerNode::status_callback(const ros2_learning_interfaces::msg::RobotStatus::SharedPtr msg)
  {
    {
      std::lock_guard<std::mutex> lock(status_mutex_);
      last_estop_ = msg->emergency_stop;
      last_mode_ = msg->mode;
    }
    status_received_.store(true);
  }

  void MissionManagerNode::check_start_mission()
  {
    if (!status_received_.load() || mission_started_.exchange(true)) {
      return;
    }
    timer_->cancel();

    mission_thread_ = std::thread(&MissionManagerNode::run_mission_sequence, this);
  }

  bool MissionManagerNode::set_robot_mode(const std::string & mode)
  {
    if (!cli_mode_->wait_for_service(3s)) {
      return false;
    }
    auto req = std::make_shared<ros2_learning_interfaces::srv::SetRobotMode::Request>();
    req->mode = mode;
    auto future = cli_mode_->async_send_request(req);
    if (future.wait_for(3s) == std::future_status::ready) {
      return future.get()->success;
    }
    return false;
  }

  bool MissionManagerNode::execute_task_blocking(const std::string & task_name, float duration)
  {
    last_task_aborted_by_estop_ = false;
    if (!action_client_->wait_for_action_server(5s)) {
      return false;
    }

    ExecuteTask::Goal goal;
    goal.task_name = task_name;
    goal.duration = duration;

    auto send_goal_options = rclcpp_action::Client<ExecuteTask>::SendGoalOptions();
    auto goal_future = action_client_->async_send_goal(goal, send_goal_options);
    if (goal_future.wait_for(5s) != std::future_status::ready) {
      return false;
    }

    auto goal_handle = goal_future.get();
    if (!goal_handle) {
      std::lock_guard<std::mutex> lock(status_mutex_);
      last_task_aborted_by_estop_ = last_estop_;
      return false;
    }

    auto result_future = action_client_->async_get_result(goal_handle);
    if (result_future.wait_for(std::chrono::duration<float>(duration + 5.0f)) != std::future_status::ready) {
      return false;
    }

    auto wrapped_result = result_future.get();
    bool ok = (wrapped_result.code == rclcpp_action::ResultCode::SUCCEEDED &&
               wrapped_result.result && wrapped_result.result->success);
    if (!ok && wrapped_result.result &&
        wrapped_result.result->message.find("Emergency Stop") != std::string::npos)
    {
      last_task_aborted_by_estop_ = true;
    }
    return ok;
  }

  bool MissionManagerNode::wait_for_resume_if_estop()
  {
    bool estop = false;
    {
      std::lock_guard<std::mutex> lock(status_mutex_);
      estop = last_estop_;
    }
    if (!last_task_aborted_by_estop_ && !estop) {
      return false;
    }
    RCLCPP_WARN(
      this->get_logger(),
      "[MISSION] Interrupted by Emergency Stop. Waiting for RESET + RESUME (mode=RUNNING)...");
    while (rclcpp::ok()) {
      bool cur_estop = true;
      std::string cur_mode;
      {
        std::lock_guard<std::mutex> lock(status_mutex_);
        cur_estop = last_estop_;
        cur_mode = last_mode_;
      }
      if (!cur_estop && cur_mode == "RUNNING") {
        RCLCPP_INFO(this->get_logger(), "[MISSION] Emergency Stop cleared and RUNNING received. Resuming mission...");
        return true;
      }
      std::this_thread::sleep_for(250ms);
    }
    return false;
  }

  void MissionManagerNode::run_mission_sequence()
  {
    RCLCPP_INFO(this->get_logger(), "[MISSION] Starting delivery");

    // 1. Set mode to RUNNING
    if (!set_robot_mode("RUNNING")) {
      RCLCPP_ERROR(this->get_logger(), "[MISSION] Failed to set RUNNING mode. Aborting mission.");
      return;
    }

    // 2. Command robot: MOVE TO DELIVERY POINT (retrying if resumed after E-Stop)
    while (rclcpp::ok()) {
      RCLCPP_INFO(this->get_logger(), "[MISSION] Dispatching movement to customer delivery point...");
      if (execute_task_blocking("MOVE_TO_DELIVERY_POINT", 5.0f)) {
        break;
      }
      if (!wait_for_resume_if_estop()) {
        RCLCPP_ERROR(this->get_logger(), "[MISSION] Delivery movement failed or was cancelled.");
        return;
      }
    }
    if (!rclcpp::ok()) {
      return;
    }

    // 3. Simulate package drop-off (DELIVER)
    set_robot_mode("DELIVERING");
    RCLCPP_INFO(this->get_logger(), "[MISSION] Delivery complete");
    std::this_thread::sleep_for(1s);
    if (!rclcpp::ok()) {
      return;
    }

    // 4. Command robot: RETURN TO BASE (retrying if resumed after E-Stop)
    set_robot_mode("RUNNING");
    while (rclcpp::ok()) {
      RCLCPP_INFO(this->get_logger(), "[MISSION] Returning to base");
      if (execute_task_blocking("RETURN_TO_BASE", 5.0f)) {
        break;
      }
      if (!wait_for_resume_if_estop()) {
        RCLCPP_ERROR(this->get_logger(), "[MISSION] Return leg failed or was cancelled.");
        return;
      }
    }
    if (!rclcpp::ok()) {
      return;
    }

    // 5. Mission Accomplished
    set_robot_mode("IDLE");
    RCLCPP_INFO(this->get_logger(), "==================================================");
    RCLCPP_INFO(this->get_logger(), "[MISSION] COMPLETE - Robot safely docked at base!");
    RCLCPP_INFO(this->get_logger(), "==================================================");
  }

  }  // namespace ros2_learning_capstone

  int main(int argc, char ** argv)
  {
    rclcpp::init(argc, argv);
    auto node = std::make_shared<ros2_learning_capstone::MissionManagerNode>();
    rclcpp::executors::MultiThreadedExecutor executor;
    executor.add_node(node);
    executor.spin();
    rclcpp::shutdown();
    return 0;
  }
  ```

---

### Step 3.7: C++ Emergency Stop Client (`include/ros2_learning_capstone/emergency_stop_client.hpp` & `src/emergency_stop_client.cpp`)
- **Purpose:** Full C++ implementation of the safety interlock client.

#### Header File (`include/ros2_learning_capstone/emergency_stop_client.hpp`)
- **Terminal:**
  ```bash
  cd ~/ros2_basics_ws/src/ros2_learning_capstone/include/ros2_learning_capstone
  touch emergency_stop_client.hpp
  gedit emergency_stop_client.hpp &
  ```
- **File Content:**
  ```cpp
  /**
   * Author: Rahul Ramasamy
   * Email: rahul.r.joshua123@gmail.com
   * GitHub: https://github.com/rahul-r-joshua
   * Portfolio: https://rahul-r-joshua.github.io/portfolio/
   */

  #pragma once

  #include <chrono>
  #include <memory>
  #include <string>

  #include "rclcpp/rclcpp.hpp"
  #include "ros2_learning_interfaces/srv/set_robot_mode.hpp"

  namespace ros2_learning_capstone
  {

  class EmergencyStopClient : public rclcpp::Node
  {
  public:
    explicit EmergencyStopClient(const rclcpp::NodeOptions & options = rclcpp::NodeOptions());
    virtual ~EmergencyStopClient() = default;

    void trigger(const std::string & mode = "EMERGENCY_STOP");

  private:
    rclcpp::Client<ros2_learning_interfaces::srv::SetRobotMode>::SharedPtr client_;
  };

  }  // namespace ros2_learning_capstone
  ```

#### Implementation File (`src/emergency_stop_client.cpp`)
- **Terminal:**
  ```bash
  cd ~/ros2_basics_ws/src/ros2_learning_capstone/src
  touch emergency_stop_client.cpp
  gedit emergency_stop_client.cpp &
  ```
- **File Content:**
  ```cpp
  /**
   * Lesson 10 Capstone: Emergency Stop & Recovery Client Utility (C++)
   * Calls /robot/set_mode with EMERGENCY_STOP or RESET to manage robot safety.
   *
   * Author: Rahul Ramasamy
   * Email: rahul.r.joshua123@gmail.com
   * GitHub: https://github.com/rahul-r-joshua
   * Portfolio: https://rahul-r-joshua.github.io/portfolio/
   */

  #include "ros2_learning_capstone/emergency_stop_client.hpp"

  #include <algorithm>
  #include <cctype>
  #include <chrono>
  #include <memory>
  #include <string>

  using namespace std::chrono_literals;

  namespace ros2_learning_capstone
  {

  EmergencyStopClient::EmergencyStopClient(const rclcpp::NodeOptions & options)
  : Node("emergency_stop_client", options)
  {
    client_ = this->create_client<ros2_learning_interfaces::srv::SetRobotMode>("/robot/set_mode");
  }

  void EmergencyStopClient::trigger(const std::string & mode)
  {
    if (!client_->wait_for_service(2s)) {
      RCLCPP_ERROR(this->get_logger(), "Robot mode service /robot/set_mode not reachable!");
      return;
    }

    auto request = std::make_shared<ros2_learning_interfaces::srv::SetRobotMode::Request>();
    request->mode = mode;

    auto future = client_->async_send_request(request);
    if (rclcpp::spin_until_future_complete(this->get_node_base_interface(), future, 5s) ==
      rclcpp::FutureReturnCode::SUCCESS)
    {
      auto response = future.get();
      if (response->success) {
        std::string upper_mode = mode;
        std::transform(upper_mode.begin(), upper_mode.end(), upper_mode.begin(),
          [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
        if (upper_mode == "EMERGENCY_STOP") {
          RCLCPP_ERROR(this->get_logger(), "[E-STOP TRIGGERED] %s", response->message.c_str());
        } else {
          RCLCPP_INFO(this->get_logger(), "[SUCCESS] %s", response->message.c_str());
        }
      } else {
        RCLCPP_WARN(this->get_logger(), "[COMMAND REJECTED] %s", response->message.c_str());
      }
    } else {
      RCLCPP_ERROR(this->get_logger(), "Failed to receive response from /robot/set_mode");
    }
  }

  }  // namespace ros2_learning_capstone

  int main(int argc, char ** argv)
  {
    rclcpp::init(argc, argv);
    auto client = std::make_shared<ros2_learning_capstone::EmergencyStopClient>();
    std::string cmd = (argc > 1) ? argv[1] : "EMERGENCY_STOP";
    client->trigger(cmd);
    rclcpp::shutdown();
    return 0;
  }
  ```

---

### Step 3.8: Launch Files (`launch/virtual_delivery_robot.launch.py` & `virtual_delivery_robot_cpp.launch.py`)

#### Python Launch File (`launch/virtual_delivery_robot.launch.py`):
- **Terminal:**
  ```bash
  cd ~/ros2_basics_ws/src/ros2_learning_capstone/launch
  touch virtual_delivery_robot.launch.py
  chmod +x virtual_delivery_robot.launch.py
  gedit virtual_delivery_robot.launch.py &
  ```
- **Code (`virtual_delivery_robot.launch.py`):**
```python
"""
Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
"""

from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, LogInfo
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node


def generate_launch_description():
    robot_name_arg = DeclareLaunchArgument(
        'robot_name',
        default_value='delivery_bot_01',
        description='Identification name for the delivery robot.'
    )
    movement_speed_arg = DeclareLaunchArgument(
        'movement_speed',
        default_value='1.0',
        description='Simulated robot speed in m/s.'
    )
    auto_start_arg = DeclareLaunchArgument(
        'auto_start',
        default_value='true',
        description='Automatically start the mission sequence.'
    )

    robot_name = LaunchConfiguration('robot_name')
    movement_speed = LaunchConfiguration('movement_speed')
    auto_start = LaunchConfiguration('auto_start')

    return LaunchDescription([
        robot_name_arg,
        movement_speed_arg,
        auto_start_arg,

        LogInfo(msg=['Starting Level 1 Capstone: Virtual Delivery Robot']),

        Node(
            package='ros2_learning_capstone',
            executable='delivery_robot_node',
            name='delivery_robot_node',
            output='screen',
            parameters=[{
                'robot_name': robot_name,
                'movement_speed': movement_speed
            }]
        ),
        Node(
            package='ros2_learning_capstone',
            executable='mission_manager_node',
            name='mission_manager_node',
            output='screen',
            parameters=[{
                'auto_start': auto_start
            }]
        ),
    ])
```

#### C++ Launch File (`launch/virtual_delivery_robot_cpp.launch.py`):
- **Terminal:**
  ```bash
  cd ~/ros2_basics_ws/src/ros2_learning_capstone/launch
  touch virtual_delivery_robot_cpp.launch.py
  chmod +x virtual_delivery_robot_cpp.launch.py
  gedit virtual_delivery_robot_cpp.launch.py &
  ```
- **Code (`virtual_delivery_robot_cpp.launch.py`):**
```python
"""
Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
"""

from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, LogInfo
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node


def generate_launch_description():
    robot_name_arg = DeclareLaunchArgument(
        'robot_name',
        default_value='delivery_bot_01',
        description='Identification name for the delivery robot.'
    )
    movement_speed_arg = DeclareLaunchArgument(
        'movement_speed',
        default_value='1.0',
        description='Simulated robot speed in m/s.'
    )
    auto_start_arg = DeclareLaunchArgument(
        'auto_start',
        default_value='true',
        description='Automatically start the mission sequence.'
    )

    robot_name = LaunchConfiguration('robot_name')
    movement_speed = LaunchConfiguration('movement_speed')
    auto_start = LaunchConfiguration('auto_start')

    return LaunchDescription([
        robot_name_arg,
        movement_speed_arg,
        auto_start_arg,

        LogInfo(msg=['Starting Level 1 Capstone (C++): Virtual Delivery Robot']),

        Node(
            package='ros2_learning_capstone',
            executable='delivery_robot_node_cpp',
            name='delivery_robot_node',
            output='screen',
            parameters=[{
                'robot_name': robot_name,
                'movement_speed': movement_speed
            }]
        ),
        Node(
            package='ros2_learning_capstone',
            executable='mission_manager_node_cpp',
            name='mission_manager_node',
            output='screen',
            parameters=[{
                'auto_start': auto_start
            }]
        ),
    ])
```

---

### Step 3.9: Package Metadata Configuration (Documented LAST!)

#### 1. Package Manifest (`package.xml`)
- **Terminal:**
  ```bash
  cd ~/ros2_basics_ws/src/ros2_learning_capstone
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
    <name>ros2_learning_capstone</name>
    <version>1.0.0</version>
    <description>Lesson 10 Capstone: Virtual Delivery Robot SimpleBot</description>
    <maintainer email="rahul.r.joshua123@gmail.com">Rahul Ramasamy</maintainer>
    <license>MIT</license>
    <author email="rahul.r.joshua123@gmail.com">Rahul Ramasamy</author>

    <buildtool_depend>ament_cmake</buildtool_depend>
    <buildtool_depend>ament_cmake_python</buildtool_depend>

    <depend>rclcpp</depend>
    <depend>rclcpp_action</depend>
    <depend>rclpy</depend>
    <depend>geometry_msgs</depend>
    <depend>tf2_ros</depend>
    <depend>ros2_learning_interfaces</depend>

    <exec_depend>launch</exec_depend>
    <exec_depend>launch_ros</exec_depend>

    <export>
      <build_type>ament_cmake</build_type>
    </export>
  </package>
  ```

#### 2. CMake Build Configuration (`CMakeLists.txt`)
- **Terminal:**
  ```bash
  cd ~/ros2_basics_ws/src/ros2_learning_capstone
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
  project(ros2_learning_capstone)

  if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    add_compile_options(-Wall -Wextra -Wpedantic)
  endif()

  find_package(ament_cmake REQUIRED)
  find_package(ament_cmake_python REQUIRED)
  find_package(rclcpp REQUIRED)
  find_package(rclcpp_action REQUIRED)
  find_package(rclpy REQUIRED)
  find_package(geometry_msgs REQUIRED)
  find_package(tf2_ros REQUIRED)
  find_package(ros2_learning_interfaces REQUIRED)

  include_directories(include)

  # Install Python package
  ament_python_install_package(${PROJECT_NAME})

  # Install Python node executables
  install(PROGRAMS
    ros2_learning_capstone/delivery_robot_node.py
    DESTINATION lib/${PROJECT_NAME}
    RENAME delivery_robot_node_py
  )

  install(PROGRAMS
    ros2_learning_capstone/delivery_robot_node.py
    DESTINATION lib/${PROJECT_NAME}
    RENAME delivery_robot_node
  )

  install(PROGRAMS
    ros2_learning_capstone/mission_manager_node.py
    DESTINATION lib/${PROJECT_NAME}
    RENAME mission_manager_node_py
  )

  install(PROGRAMS
    ros2_learning_capstone/mission_manager_node.py
    DESTINATION lib/${PROJECT_NAME}
    RENAME mission_manager_node
  )

  install(PROGRAMS
    ros2_learning_capstone/emergency_stop_client.py
    DESTINATION lib/${PROJECT_NAME}
    RENAME emergency_stop_client_py
  )

  install(PROGRAMS
    ros2_learning_capstone/emergency_stop_client.py
    DESTINATION lib/${PROJECT_NAME}
    RENAME emergency_stop_client
  )

  # Optional / Challenge Solutions (built automatically if solutions/ files are present)
  if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/solutions/safety_watchdog_node.py")
    install(PROGRAMS
      solutions/safety_watchdog_node.py
      DESTINATION lib/${PROJECT_NAME}
      RENAME safety_watchdog_node
    )
    install(PROGRAMS
      solutions/safety_watchdog_node.py
      DESTINATION lib/${PROJECT_NAME}
      RENAME safety_watchdog_node_py
    )
  endif()

  # C++ Executables
  add_executable(delivery_robot_node_cpp src/delivery_robot_node.cpp)
  ament_target_dependencies(delivery_robot_node_cpp
    rclcpp
    rclcpp_action
    geometry_msgs
    tf2_ros
    ros2_learning_interfaces
  )

  add_executable(mission_manager_node_cpp src/mission_manager_node.cpp)
  ament_target_dependencies(mission_manager_node_cpp
    rclcpp
    rclcpp_action
    ros2_learning_interfaces
  )

  add_executable(emergency_stop_client_cpp src/emergency_stop_client.cpp)
  ament_target_dependencies(emergency_stop_client_cpp
    rclcpp
    ros2_learning_interfaces
  )

  # Install core C++ executables
  install(TARGETS
    delivery_robot_node_cpp
    mission_manager_node_cpp
    emergency_stop_client_cpp
    DESTINATION lib/${PROJECT_NAME}
  )

  # Optional / Challenge C++ Executable
  if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/solutions/safety_watchdog_node.cpp")
    add_executable(safety_watchdog_node_cpp solutions/safety_watchdog_node.cpp)
    ament_target_dependencies(safety_watchdog_node_cpp
      rclcpp
      ros2_learning_interfaces
    )
    install(TARGETS
      safety_watchdog_node_cpp
      DESTINATION lib/${PROJECT_NAME}
    )
  endif()

  # Install launch files
  install(DIRECTORY
    launch
    DESTINATION share/${PROJECT_NAME}
  )

  install(DIRECTORY include/
    DESTINATION include
  )

  ament_package()
  ```

---

## 🔨 Stage 4: Build & Sourcing

Build the capstone package with `colcon`:

```bash
cd ~/ros2_basics_ws
source /opt/ros/humble/setup.bash
colcon build --symlink-install --packages-select ros2_learning_capstone
source install/setup.bash
```

---

## ▶️ Stage 5: Multi-Terminal Execution & Verification

> [!CAUTION]
> **Run Option A (Python) OR Option B (C++), Not Both at Once**
>
> Both `virtual_delivery_robot.launch.py` and `virtual_delivery_robot_cpp.launch.py` launch `/delivery_robot_node` and `/mission_manager_node`. Stop Option A (`Ctrl+C`) before running Option B.

### Option A: Complete Python System Launch
```bash
# Terminal 1: Launch delivery robot & mission manager
source ~/ros2_basics_ws/install/setup.bash
ros2 launch ros2_learning_capstone virtual_delivery_robot.launch.py movement_speed:=2.0
```
*What this runs:* Launches both Python capstone nodes together (`delivery_robot_node` and `mission_manager_node`) so the robot automatically picks up and delivers a package, then returns to base. Leave it running while inspecting in Terminals 2–4.

*Expected Output:* Shows both nodes starting and stepping through delivery progress (`20%` $\to$ `100%`), `DELIVERING`, and returning to base (`IDLE`):
```text
[INFO] [launch.user]: Starting Level 1 Capstone: Virtual Delivery Robot
[INFO] [delivery_robot_node-1]: process started with pid [...]
[INFO] [mission_manager_node-2]: process started with pid [...]
[mission_manager_node-2] [INFO] [...] [mission_manager_node]: [MISSION] Mission Manager ready. Waiting for robot telemetry...
[delivery_robot_node-1] [INFO] [...] [delivery_robot_node]: [ROBOT] Delivery Robot 'delivery_bot_01' online in mode [IDLE].
[mission_manager_node-2] [INFO] [...] [mission_manager_node]: [MISSION] Starting delivery
[delivery_robot_node-1] [INFO] [...] [delivery_robot_node]: [ROBOT] Mode set to [RUNNING].
[mission_manager_node-2] [INFO] [...] [mission_manager_node]: [MISSION] Dispatching movement to customer delivery point...
[delivery_robot_node-1] [INFO] [...] [delivery_robot_node]: [ROBOT] Moving to delivery point
[delivery_robot_node-1] [INFO] [...] [delivery_robot_node]: [ROBOT] Progress: 20%
...
[delivery_robot_node-1] [INFO] [...] [delivery_robot_node]: [ROBOT] Progress: 100%
[delivery_robot_node-1] [INFO] [...] [delivery_robot_node]: [ROBOT] Mode set to [DELIVERING].
[mission_manager_node-2] [INFO] [...] [mission_manager_node]: [MISSION] Delivery complete
```

### Option B: Complete C++ System Launch
```bash
# Terminal 1: Launch C++ delivery robot & C++ mission manager
source ~/ros2_basics_ws/install/setup.bash
ros2 launch ros2_learning_capstone virtual_delivery_robot_cpp.launch.py movement_speed:=2.0
```
*What this runs:* Launches the compiled C++ versions (`delivery_robot_node_cpp` and `mission_manager_node_cpp`) to run the exact same delivery mission (run Option A or Option B, not both).

*Expected Output:* Logs the C++ launch banner and completes the delivery and return sequence:
```text
[INFO] [launch.user]: Starting Level 1 Capstone (C++): Virtual Delivery Robot
[INFO] [delivery_robot_node_cpp-1]: process started with pid [...]
[INFO] [mission_manager_node_cpp-2]: process started with pid [...]
[delivery_robot_node_cpp-1] [INFO] [...] [delivery_robot_node]: [ROBOT] Delivery Robot 'delivery_bot_01' online in mode [IDLE].
[mission_manager_node_cpp-2] [INFO] [...] [mission_manager_node]: [MISSION] Mission Manager ready (C++). Waiting for robot telemetry...
[mission_manager_node_cpp-2] [INFO] [...] [mission_manager_node]: [MISSION] Starting delivery
[delivery_robot_node_cpp-1] [INFO] [...] [delivery_robot_node]: [ROBOT] Mode set to [RUNNING].
...
[mission_manager_node_cpp-2] [INFO] [...] [mission_manager_node]: [MISSION] COMPLETE - Robot safely docked at base!
```

### Terminal 2: Monitor Real-Time Robot Telemetry
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 topic echo /robot/status
```
*What this checks:* Watches live `RobotStatus` updates at 2 Hz on `/robot/status` so you can see battery percentage, current mission mode, and whether Emergency Stop is active. Press `Ctrl+C` to stop.

*Expected Output:* Streams `TRANSIENT_LOCAL` `RobotStatus` snapshots every 0.5 seconds (battery decreases slightly each tick):
```text
robot_name: delivery_bot_01
battery_percentage: 99.5
mode: RUNNING
emergency_stop: false
---
```

### Terminal 3: Observe Coordinate Frames in Real Time

> **Note on TF2 Echo in ROS 2 Humble:**  
> Unlike ROS 1, ROS 2 Humble's `tf2_echo` utility does not accept a `--times` parameter. To observe the live dynamic transform without indefinite streaming, use `timeout 3s` or press `Ctrl+C`.

#### Option A: Stream Live Dynamic Transforms
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run tf2_ros tf2_echo world delivery_bot_01
```
*What this checks:* Prints the robot's live `X` coordinate moving from `0.0 m` (base dock) toward `5.0 m` (delivery point) and back relative to `world`. Press `Ctrl+C` to stop.

*Expected Output:* Streams the live position, quaternion, RPY angles, and 4x4 transform matrix once per second:
```text
At time ...
- Translation: [5.000, 0.000, 0.000]
- Rotation: in Quaternion (xyzw) [0.000, 0.000, 0.000, 1.000]
- Rotation: in RPY (radian) [0.000, -0.000, 0.000]
- Rotation: in RPY (degree) [0.000, -0.000, 0.000]
- Matrix:
  1.000  0.000  0.000  5.000
  0.000  1.000  0.000  0.000
  0.000  0.000  1.000  0.000
  0.000  0.000  0.000  1.000
```

#### Option B: Exit Automatically After 3 Seconds
```bash
source ~/ros2_basics_ws/install/setup.bash
timeout 3s ros2 run tf2_ros tf2_echo world delivery_bot_01
```
*What this checks:* Runs the exact same `world` $\to$ `delivery_bot_01` transform check as Option A, but automatically stops after 3 seconds (`timeout 3s`) so you don't need to press `Ctrl+C`.

*Expected Output:* Prints ~2–3 transform snapshots of `delivery_bot_01` moving along `x` between `0.000` and `5.000`, then exits cleanly after 3 seconds:
```text
At time ...
- Translation: [4.000, 0.000, 0.000]
- Rotation: in Quaternion (xyzw) [0.000, 0.000, 0.000, 1.000]
- Rotation: in RPY (radian) [0.000, -0.000, 0.000]
- Rotation: in RPY (degree) [0.000, -0.000, 0.000]
```

### Terminal 4: Test Emergency Stop & Recovery Cycle

#### Step 1: Trigger Emergency Stop Mid-Mission
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_capstone emergency_stop_client EMERGENCY_STOP
```
*What this runs:* Calls the `/robot/set_mode` service with `EMERGENCY_STOP` to immediately lock the robot's wheels and abort any active delivery task.

*Expected Output:* Terminal 4 confirms the E-Stop was engaged (and Terminal 1 aborts the mission):
```text
[ERROR] [...] [emergency_stop_client]: [E-STOP TRIGGERED] EMERGENCY STOP TRIGGERED! All motion disabled.
```

#### Step 2: Reset the Safety Interlock
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_capstone emergency_stop_client RESET
```
*What this runs:* Clears the Emergency Stop safety latch via `/robot/set_mode` so the robot returns to a safe `IDLE` state and can accept commands again.

*Expected Output:* Confirms the safety lock was cleared and the robot is back in `IDLE`:
```text
[INFO] [...] [emergency_stop_client]: [SUCCESS] System reset to IDLE.
```

#### Step 3: Resume Normal Operations
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_capstone emergency_stop_client RESUME
```
*What this runs:* Sends `RESUME` to `/robot/set_mode`, switching the robot back into `RUNNING` mode after an E-Stop reset.

*Expected Output:* Confirms the robot transitioned back to `RUNNING`:
```text
[INFO] [...] [emergency_stop_client]: [SUCCESS] Mode set to [RUNNING].
```

---

## ⚠️ Stage 6: Common Beginner Pitfalls & Troubleshooting

| Symptom | Cause | Solution |
| :--- | :--- | :--- |
| `Unknown interface type ExecuteTask` | `ros2_learning_interfaces` not built first | Run `colcon build --packages-select ros2_learning_interfaces` and source `install/setup.bash` |
| `Cannot change mode while EMERGENCY STOP` | Operator did not reset after E-stop | Send `RESET` command before issuing `RESUME` or `RUNNING` |
| TF2 echo shows `frame does not exist` | Robot name argument does not match frame query | Check the active frame name in `ros2 topic echo /robot/status` |

---

## 💡 Practice Questions

Before checking the solutions, attempt these practice exercises independently:

### Question 1: Autonomous Safety Watchdog Node
Design a safety watchdog node (Python or C++) called `CapstoneSafetyWatchdog` that:
1. Subscribes to `/robot/status` (`ros2_learning_interfaces/msg/RobotStatus`).
2. Monitors the continuous battery percentage drain.
3. Once battery drops below a critical threshold (e.g. 20.0%), automatically triggers `/robot/set_mode` with `EMERGENCY_STOP`.
4. Uses a latch flag so it does not spam the service after E-stop is triggered.

### Question 2: Resuming an Interrupted Mission
Describe the step-by-step procedure required for an operator or supervisor node to recover a SimpleBot that was halted by an emergency stop:
1. Which command must be sent to clear the safety interlock?
2. What state does the robot enter upon clearing the interlock?
3. Which command transitions the robot back to autonomous execution?

> 💡 **Solutions & Run Commands:** See [solutions/README.md](solutions/README.md) for complete Python & C++ `CapstoneSafetyWatchdog` code, build steps, run commands, and Question 2 recovery steps.

---

## 🎓 Congratulations! You Have Completed Level 1: ROS 2 Fundamentals!

You have designed, implemented, built, debugged, and verified a full-scale 10-lesson curriculum in ROS 2 Humble using both **Python** and **C++**:
- Clean `ament_cmake` and `ament_cmake_python` hybrid packages.
- Zero leftover test bloat or test dependencies.
- Production-grade practices: deterministic lifecycles, coordinate transforms, multi-threaded action servers, dynamic parameters, and robust safety interlocks.

- ⬅️ **Previous Lesson:** [Lesson 09: Managed Lifecycle Nodes](../ros2_learning_lifecycle/README.md)
- 🏠 **Curriculum Home:** [Master README](../Master_Readme.md)
