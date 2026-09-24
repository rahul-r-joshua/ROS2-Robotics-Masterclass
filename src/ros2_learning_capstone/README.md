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

#### 2. Inspect Custom Service Interface:
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 interface show ros2_learning_interfaces/srv/SetRobotMode
```

#### 3. Inspect Custom Action Interface:
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 interface show ros2_learning_interfaces/action/ExecuteTask
```

---

## 📁 Stage 2: Package Creation & Directory Setup

Initialize package using `ament_cmake` in `~/ros2_basics_ws/src`:

```bash
cd ~/ros2_basics_ws/src
ros2 pkg create --build-type ament_cmake ros2_learning_capstone --dependencies rclcpp rclcpp_action rclpy geometry_msgs tf2_ros ros2_learning_interfaces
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
  Lesson 10 Capstone: Virtual Delivery Robot (Python)
  Simulates an autonomous delivery robot:
  - Action Server: /robot/delivery_task (ExecuteTask.action)
  - Service Server: /robot/set_mode (SetRobotMode.srv)
  - Topic Publisher: /robot/status (RobotStatus.msg @ 2 Hz)
  - Dynamic TF2 Broadcaster: 'world' -> '<robot_name>'
  - Dynamic parameters: robot_name, movement_speed, battery_drain_rate

  Author: Rahul Ramasamy
  """

  import time
  import rclpy
  from rclpy.executors import ExternalShutdownException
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
          self.movement_speed = self.get_parameter('movement_speed').value
          self.battery_drain_rate = self.get_parameter('battery_drain_rate').value

          # Robot internal state
          self.current_mode = 'IDLE'
          self.battery = 100.0
          self.emergency_stop = False
          self.current_x = 0.0

          # 2. Topic Publisher: RobotStatus (Transient Local QoS for late-joining monitors)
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

      def _publish_status(self):
          if not self.emergency_stop and self.battery > 0.0:
              self.battery = max(0.0, self.battery - (self.battery_drain_rate * 0.5))

          msg = RobotStatus()
          msg.robot_name = self.robot_name
          msg.battery_percentage = round(self.battery, 1)
          msg.mode = self.current_mode
          msg.emergency_stop = self.emergency_stop
          self.status_pub.publish(msg)

          # Broadcast TF2 transform 'world' -> robot frame
          t = TransformStamped()
          t.header.stamp = self.get_clock().now().to_msg()
          t.header.frame_id = 'world'
          t.child_frame_id = self.robot_name
          t.transform.translation.x = round(self.current_x, 3)
          t.transform.translation.y = 0.0
          t.transform.translation.z = 0.0
          t.transform.rotation.w = 1.0
          self.tf_broadcaster.sendTransform(t)

      def _handle_mode_request(self, req, resp):
          mode = req.mode.upper().strip()
          if mode == 'EMERGENCY_STOP':
              self.emergency_stop = True
              self.current_mode = 'EMERGENCY_STOP'
              resp.success = True
              resp.message = "EMERGENCY STOP TRIGGERED! All motion disabled."
              self.get_logger().error(f"[ROBOT] {resp.message}")
              return resp

          if mode == 'RESET':
              self.emergency_stop = False
              self.current_mode = 'IDLE'
              resp.success = True
              resp.message = "System reset to IDLE."
              self.get_logger().info(f"[ROBOT] {resp.message}")
              return resp

          if self.emergency_stop:
              resp.success = False
              resp.message = "Cannot change mode while EMERGENCY STOP is engaged. Send RESET first."
              self.get_logger().warn(f"[ROBOT] {resp.message}")
              return resp

          if mode in ('IDLE', 'RUNNING', 'DELIVERING', 'RESUME'):
              self.current_mode = 'RUNNING' if mode == 'RESUME' else mode
              resp.success = True
              resp.message = f"Mode set to [{self.current_mode}]."
              self.get_logger().info(f"[ROBOT] {resp.message}")
          else:
              resp.success = False
              resp.message = f"Unsupported mode: {mode}"
              self.get_logger().warn(f"[ROBOT] {resp.message}")

          return resp

      def _goal_callback(self, goal_request):
          if self.emergency_stop:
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
          duration = goal_handle.request.duration
          feedback = ExecuteTask.Feedback()
          result = ExecuteTask.Result()

          direction = 1.0 if "DELIVERY" in task_name.upper() else -1.0
          start_x = self.current_x
          target_x = 5.0 if direction > 0 else 0.0

          if direction > 0:
              self.get_logger().info("[ROBOT] Moving to delivery point")
          else:
              self.get_logger().info("[ROBOT] Returning to base dock")

          elapsed = 0.0
          step_dt = 0.25

          while elapsed < duration:
              if goal_handle.is_cancel_requested or self.emergency_stop:
                  goal_handle.canceled()
                  result.success = False
                  result.message = "Mission task aborted early."
                  self.get_logger().warn(f"[ROBOT] {result.message}")
                  return result

              time.sleep(step_dt)
              elapsed = min(elapsed + step_dt, duration)
              progress_ratio = elapsed / duration
              self.current_x = start_x + (target_x - start_x) * progress_ratio

              pct = round(progress_ratio * 100.0)
              feedback.progress = float(pct)
              goal_handle.publish_feedback(feedback)

              if pct % 20 == 0 or pct == 100:
                  self.get_logger().info(f"[ROBOT] Progress: {pct}%")

          goal_handle.succeed()
          result.success = True
          result.message = f"Task '{task_name}' finished successfully."
          return result


  def main(args=None):
      rclpy.init(args=args)
      node = DeliveryRobotNode()
      try:
          rclpy.spin(node)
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
  Lesson 10 Capstone: Mission Manager Node (Python)
  Orchestrates delivery mission:
  IDLE -> START -> MOVE TO DELIVERY POINT -> DELIVER -> RETURN -> COMPLETE
  Monitors /robot/status and coordinates /robot/set_mode and /robot/delivery_task.

  Author: Rahul Ramasamy
  """

  import time
  import rclpy
  from rclpy.executors import ExternalShutdownException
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
          self.mission_started = False
          self.get_logger().info("[MISSION] Mission Manager ready. Waiting for robot telemetry...")

          if self.auto_start:
              self.timer = self.create_timer(1.0, self._start_mission_sequence)

      def _status_callback(self, msg: RobotStatus):
          self.last_status = msg

      def _start_mission_sequence(self):
          if self.mission_started:
              return
          if self.last_status is None:
              return

          self.mission_started = True
          self.timer.cancel()

          self.get_logger().info("[MISSION] Starting delivery")
          
          # 1. Set mode to RUNNING
          if not self._set_robot_mode('RUNNING'):
              self.get_logger().error("[MISSION] Failed to set RUNNING mode. Aborting mission.")
              return

          # 2. Command robot: MOVE TO DELIVERY POINT
          self.get_logger().info("[MISSION] Dispatching movement to customer delivery point...")
          success = self._execute_task_blocking("MOVE_TO_DELIVERY_POINT", 5.0)
          if not success:
              self.get_logger().error("[MISSION] Delivery movement failed or was cancelled.")
              return

          # 3. Simulate package drop-off (DELIVER)
          self._set_robot_mode('DELIVERING')
          self.get_logger().info("[MISSION] Delivery complete")
          time.sleep(1.0)

          # 4. Command robot: RETURN TO BASE
          self._set_robot_mode('RUNNING')
          self.get_logger().info("[MISSION] Returning to base")
          return_success = self._execute_task_blocking("RETURN_TO_BASE", 5.0)
          if not return_success:
              self.get_logger().error("[MISSION] Return leg failed or was cancelled.")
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
          future = self.cli_mode.call_async(req)
          rclpy.spin_until_future_complete(self, future)
          res = future.result()
          return res.success if res else False

      def _execute_task_blocking(self, task_name: str, duration: float) -> bool:
          if not self.action_client.wait_for_server(timeout_sec=5.0):
              return False

          goal = ExecuteTask.Goal()
          goal.task_name = task_name
          goal.duration = duration

          future = self.action_client.send_goal_async(goal)
          rclpy.spin_until_future_complete(self, future)
          goal_handle = future.result()

          if not goal_handle.accepted:
              return False

          res_future = goal_handle.get_result_async()
          rclpy.spin_until_future_complete(self, res_future)
          result = res_future.result()
          return result.result.success


  def main(args=None):
      rclpy.init(args=args)
      node = MissionManagerNode()
      try:
          rclpy.spin(node)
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
  Lesson 10 Capstone: Emergency Stop & Recovery Client Utility (Python)
  Calls /robot/set_mode with EMERGENCY_STOP or RESET to manage robot safety.

  Author: Rahul Ramasamy
  """

  import sys
  import rclpy
  from rclpy.executors import ExternalShutdownException
  from rclpy.node import Node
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
          rclpy.spin_until_future_complete(self, future)
          res = future.result()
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
      cmd = sys.argv[1] if len(sys.argv) > 1 else 'EMERGENCY_STOP'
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

### Step 3.5: C++ Delivery Robot Node (`src/delivery_robot_node.cpp`)
- **Purpose:** Full C++ implementation of the delivery robot.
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
   */

  #include <algorithm>
  #include <chrono>
  #include <cmath>
  #include <memory>
  #include <string>
  #include <thread>

  #include "rclcpp/rclcpp.hpp"
  #include "rclcpp_action/rclcpp_action.hpp"
  #include "geometry_msgs/msg/transform_stamped.hpp"
  #include "tf2_ros/transform_broadcaster.h"
  #include "ros2_learning_interfaces/msg/robot_status.hpp"
  #include "ros2_learning_interfaces/srv/set_robot_mode.hpp"
  #include "ros2_learning_interfaces/action/execute_task.hpp"

  using namespace std::chrono_literals;

  class DeliveryRobotNode : public rclcpp::Node
  {
  public:
    using ExecuteTask = ros2_learning_interfaces::action::ExecuteTask;
    using GoalHandleExecuteTask = rclcpp_action::ServerGoalHandle<ExecuteTask>;

    DeliveryRobotNode()
    : Node("delivery_robot_node"),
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

  private:
    void publish_status()
    {
      if (!emergency_stop_ && battery_ > 0.0) {
        battery_ = std::max(0.0, battery_ - (battery_drain_rate_ * 0.5));
      }

      auto msg = ros2_learning_interfaces::msg::RobotStatus();
      msg.robot_name = robot_name_;
      msg.battery_percentage = static_cast<float>(std::round(battery_ * 10.0) / 10.0);
      msg.mode = current_mode_;
      msg.emergency_stop = emergency_stop_;
      status_pub_->publish(msg);

      geometry_msgs::msg::TransformStamped t;
      t.header.stamp = this->get_clock()->now();
      t.header.frame_id = "world";
      t.child_frame_id = robot_name_;
      t.transform.translation.x = std::round(current_x_ * 1000.0) / 1000.0;
      t.transform.translation.y = 0.0;
      t.transform.translation.z = 0.0;
      t.transform.rotation.w = 1.0;
      tf_broadcaster_->sendTransform(t);
    }

    void handle_mode_request(
      const std::shared_ptr<ros2_learning_interfaces::srv::SetRobotMode::Request> req,
      std::shared_ptr<ros2_learning_interfaces::srv::SetRobotMode::Response> resp)
    {
      std::string mode = req->mode;
      std::transform(mode.begin(), mode.end(), mode.begin(), ::toupper);

      if (mode == "EMERGENCY_STOP") {
        emergency_stop_ = true;
        current_mode_ = "EMERGENCY_STOP";
        resp->success = true;
        resp->message = "EMERGENCY STOP TRIGGERED! All motion disabled.";
        RCLCPP_ERROR(this->get_logger(), "[ROBOT] %s", resp->message.c_str());
        return;
      }

      if (mode == "RESET") {
        emergency_stop_ = false;
        current_mode_ = "IDLE";
        resp->success = true;
        resp->message = "System reset to IDLE.";
        RCLCPP_INFO(this->get_logger(), "[ROBOT] %s", resp->message.c_str());
        return;
      }

      if (emergency_stop_) {
        resp->success = false;
        resp->message = "Cannot change mode while EMERGENCY STOP is engaged. Send RESET first.";
        RCLCPP_WARN(this->get_logger(), "[ROBOT] %s", resp->message.c_str());
        return;
      }

      if (mode == "IDLE" || mode == "RUNNING" || mode == "DELIVERING" || mode == "RESUME") {
        current_mode_ = (mode == "RESUME") ? "RUNNING" : mode;
        resp->success = true;
        resp->message = "Mode set to [" + current_mode_ + "].";
        RCLCPP_INFO(this->get_logger(), "[ROBOT] %s", resp->message.c_str());
      } else {
        resp->success = false;
        resp->message = "Unsupported mode: " + mode;
        RCLCPP_WARN(this->get_logger(), "[ROBOT] %s", resp->message.c_str());
      }
    }

    rclcpp_action::GoalResponse handle_goal(
      const rclcpp_action::GoalUUID & /*uuid*/,
      std::shared_ptr<const ExecuteTask::Goal> goal)
    {
      if (emergency_stop_) {
        RCLCPP_ERROR(this->get_logger(), "[ROBOT] Rejected goal: Emergency Stop is active!");
        return rclcpp_action::GoalResponse::REJECT;
      }
      if (goal->duration <= 0.0f) {
        return rclcpp_action::GoalResponse::REJECT;
      }
      return rclcpp_action::GoalResponse::ACCEPT_AND_EXECUTE;
    }

    rclcpp_action::CancelResponse handle_cancel(
      const std::shared_ptr<GoalHandleExecuteTask> /*goal_handle*/)
    {
      RCLCPP_WARN(this->get_logger(), "[ROBOT] Received mission cancellation request.");
      return rclcpp_action::CancelResponse::ACCEPT;
    }

    void handle_accepted(const std::shared_ptr<GoalHandleExecuteTask> goal_handle)
    {
      std::thread{std::bind(&DeliveryRobotNode::execute_task, this, std::placeholders::_1), goal_handle}.detach();
    }

    void execute_task(const std::shared_ptr<GoalHandleExecuteTask> goal_handle)
    {
      auto task_name = goal_handle->get_goal()->task_name;
      auto duration = goal_handle->get_goal()->duration;
      auto feedback = std::make_shared<ExecuteTask::Feedback>();
      auto result = std::make_shared<ExecuteTask::Result>();

      bool is_delivery = (task_name.find("DELIVERY") != std::string::npos ||
                          task_name.find("delivery") != std::string::npos);
      double direction = is_delivery ? 1.0 : -1.0;
      double start_x = current_x_;
      double target_x = (direction > 0.0) ? 5.0 : 0.0;

      if (direction > 0.0) {
        RCLCPP_INFO(this->get_logger(), "[ROBOT] Moving to delivery point");
      } else {
        RCLCPP_INFO(this->get_logger(), "[ROBOT] Returning to base dock");
      }

      double elapsed = 0.0;
      double step_dt = 0.25;

      while (elapsed < duration) {
        if (goal_handle->is_canceling() || emergency_stop_) {
          result->success = false;
          result->message = "Mission task aborted early.";
          goal_handle->canceled(result);
          RCLCPP_WARN(this->get_logger(), "[ROBOT] %s", result->message.c_str());
          return;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(250));
        elapsed = std::min(elapsed + step_dt, static_cast<double>(duration));
        double progress_ratio = elapsed / duration;
        current_x_ = start_x + (target_x - start_x) * progress_ratio;

        int pct = static_cast<int>(std::round(progress_ratio * 100.0));
        feedback->progress = static_cast<float>(pct);
        goal_handle->publish_feedback(feedback);

        if (pct % 20 == 0 || pct == 100) {
          RCLCPP_INFO(this->get_logger(), "[ROBOT] Progress: %d%%", pct);
        }
      }

      result->success = true;
      result->message = "Task '" + task_name + "' finished successfully.";
      goal_handle->succeed(result);
    }

    std::string robot_name_;
    double movement_speed_;
    double battery_drain_rate_;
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

  int main(int argc, char ** argv)
  {
    rclcpp::init(argc, argv);
    auto node = std::make_shared<DeliveryRobotNode>();
    rclcpp::executors::MultiThreadedExecutor executor;
    executor.add_node(node);
    executor.spin();
    rclcpp::shutdown();
    return 0;
  }
  ```

---

### Step 3.6: C++ Mission Manager Node (`src/mission_manager_node.cpp`)
- **Purpose:** Full C++ implementation of the mission manager node.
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
   */

  #include <chrono>
  #include <memory>
  #include <string>
  #include <thread>

  #include "rclcpp/rclcpp.hpp"
  #include "rclcpp_action/rclcpp_action.hpp"
  #include "ros2_learning_interfaces/msg/robot_status.hpp"
  #include "ros2_learning_interfaces/srv/set_robot_mode.hpp"
  #include "ros2_learning_interfaces/action/execute_task.hpp"

  using namespace std::chrono_literals;

  class MissionManagerNode : public rclcpp::Node
  {
  public:
    using ExecuteTask = ros2_learning_interfaces::action::ExecuteTask;
    using GoalHandleExecuteTask = rclcpp_action::ClientGoalHandle<ExecuteTask>;

    MissionManagerNode()
    : Node("mission_manager_node"), mission_started_(false), status_received_(false)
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

  private:
    void status_callback(const ros2_learning_interfaces::msg::RobotStatus::SharedPtr /*msg*/)
    {
      status_received_ = true;
    }

    void check_start_mission()
    {
      if (mission_started_ || !status_received_) {
        return;
      }
      mission_started_ = true;
      timer_->cancel();

      std::thread([this]() {
        run_mission_sequence();
      }).detach();
    }

    bool set_robot_mode(const std::string & mode)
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

    bool execute_task_blocking(const std::string & task_name, float duration)
    {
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
        return false;
      }

      auto result_future = action_client_->async_get_result(goal_handle);
      if (result_future.wait_for(std::chrono::duration<float>(duration + 5.0f)) != std::future_status::ready) {
        return false;
      }

      auto wrapped_result = result_future.get();
      return (wrapped_result.code == rclcpp_action::ResultCode::SUCCEEDED &&
              wrapped_result.result->success);
    }

    void run_mission_sequence()
    {
      RCLCPP_INFO(this->get_logger(), "[MISSION] Starting delivery");

      // 1. Set mode to RUNNING
      if (!set_robot_mode("RUNNING")) {
        RCLCPP_ERROR(this->get_logger(), "[MISSION] Failed to set RUNNING mode. Aborting mission.");
        return;
      }

      // 2. Command robot: MOVE TO DELIVERY POINT
      RCLCPP_INFO(this->get_logger(), "[MISSION] Dispatching movement to customer delivery point...");
      bool success = execute_task_blocking("MOVE_TO_DELIVERY_POINT", 5.0f);
      if (!success) {
        RCLCPP_ERROR(this->get_logger(), "[MISSION] Delivery movement failed or was cancelled.");
        return;
      }

      // 3. Simulate package drop-off (DELIVER)
      set_robot_mode("DELIVERING");
      RCLCPP_INFO(this->get_logger(), "[MISSION] Delivery complete");
      std::this_thread::sleep_for(1s);

      // 4. Command robot: RETURN TO BASE
      set_robot_mode("RUNNING");
      RCLCPP_INFO(this->get_logger(), "[MISSION] Returning to base");
      bool return_success = execute_task_blocking("RETURN_TO_BASE", 5.0f);
      if (!return_success) {
        RCLCPP_ERROR(this->get_logger(), "[MISSION] Return leg failed or was cancelled.");
        return;
      }

      // 5. Mission Accomplished
      set_robot_mode("IDLE");
      RCLCPP_INFO(this->get_logger(), "==================================================");
      RCLCPP_INFO(this->get_logger(), "[MISSION] COMPLETE - Robot safely docked at base!");
      RCLCPP_INFO(this->get_logger(), "==================================================");
    }

    bool auto_start_;
    bool mission_started_;
    bool status_received_;

    rclcpp::Subscription<ros2_learning_interfaces::msg::RobotStatus>::SharedPtr sub_status_;
    rclcpp::Client<ros2_learning_interfaces::srv::SetRobotMode>::SharedPtr cli_mode_;
    rclcpp_action::Client<ExecuteTask>::SharedPtr action_client_;
    rclcpp::TimerBase::SharedPtr timer_;
  };

  int main(int argc, char ** argv)
  {
    rclcpp::init(argc, argv);
    auto node = std::make_shared<MissionManagerNode>();
    rclcpp::executors::MultiThreadedExecutor executor;
    executor.add_node(node);
    executor.spin();
    rclcpp::shutdown();
    return 0;
  }
  ```

---

### Step 3.7: C++ Emergency Stop Client (`src/emergency_stop_client.cpp`)
- **Purpose:** Full C++ implementation of the safety interlock client.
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
   */

  #include <chrono>
  #include <memory>
  #include <string>
  #include "rclcpp/rclcpp.hpp"
  #include "ros2_learning_interfaces/srv/set_robot_mode.hpp"

  using namespace std::chrono_literals;

  class EmergencyStopClient : public rclcpp::Node
  {
  public:
    EmergencyStopClient()
    : Node("emergency_stop_client")
    {
      client_ = this->create_client<ros2_learning_interfaces::srv::SetRobotMode>("/robot/set_mode");
    }

    void trigger(const std::string & mode = "EMERGENCY_STOP")
    {
      if (!client_->wait_for_service(2s)) {
        RCLCPP_ERROR(this->get_logger(), "Robot mode service /robot/set_mode not reachable!");
        return;
      }

      auto request = std::make_shared<ros2_learning_interfaces::srv::SetRobotMode::Request>();
      request->mode = mode;

      auto future = client_->async_send_request(request);
      if (rclcpp::spin_until_future_complete(this->get_node_base_interface(), future) ==
        rclcpp::FutureReturnCode::SUCCESS)
      {
        auto response = future.get();
        if (response->success) {
          if (mode == "EMERGENCY_STOP") {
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

  private:
    rclcpp::Client<ros2_learning_interfaces::srv::SetRobotMode>::SharedPtr client_;
  };

  int main(int argc, char ** argv)
  {
    rclcpp::init(argc, argv);
    auto client = std::make_shared<EmergencyStopClient>();
    std::string cmd = (argc > 1) ? argv[1] : "EMERGENCY_STOP";
    client->trigger(cmd);
    rclcpp::shutdown();
    return 0;
  }
  ```

---

### Step 3.8: Launch Files (`launch/virtual_delivery_robot.launch.py` & `virtual_delivery_robot_cpp.launch.py`)

#### Python Launch File (`launch/virtual_delivery_robot.launch.py`):
```python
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
```python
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

  install(PROGRAMS
    solutions/safety_watchdog_node.py
    DESTINATION lib/${PROJECT_NAME}
    RENAME safety_watchdog_node_py
  )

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

  add_executable(safety_watchdog_node_cpp solutions/safety_watchdog_node.cpp)
  ament_target_dependencies(safety_watchdog_node_cpp
    rclcpp
    ros2_learning_interfaces
  )

  install(TARGETS
    delivery_robot_node_cpp
    mission_manager_node_cpp
    emergency_stop_client_cpp
    safety_watchdog_node_cpp
    DESTINATION lib/${PROJECT_NAME}
  )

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

### Option A: Complete Python System Launch
```bash
# Terminal 1: Launch delivery robot & mission manager
ros2 launch ros2_learning_capstone virtual_delivery_robot.launch.py movement_speed:=2.0
```

### Option B: Complete C++ System Launch
```bash
# Terminal 1: Launch C++ delivery robot & C++ mission manager
ros2 launch ros2_learning_capstone virtual_delivery_robot_cpp.launch.py movement_speed:=2.0
```

### Terminal 2: Monitor Real-Time Robot Telemetry
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 topic echo /robot/status
```

### Terminal 3: Observe Coordinate Frames in Real Time

> **Note on TF2 Echo in ROS 2 Humble:**  
> Unlike ROS 1, ROS 2 Humble's `tf2_echo` utility does not accept a `--times` parameter. To observe the live dynamic transform without indefinite streaming, use `timeout 3s` or press `Ctrl+C`.

#### Option A: Stream Live Dynamic Transforms
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run tf2_ros tf2_echo world delivery_bot_01
```

#### Option B: Exit Automatically After 3 Seconds
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
timeout 3s ros2 run tf2_ros tf2_echo world delivery_bot_01
```

### Terminal 4: Test Emergency Stop & Recovery Cycle

#### Step 1: Trigger Emergency Stop Mid-Mission
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_capstone emergency_stop_client EMERGENCY_STOP
```
*(Notice: Robot halts immediately, active action goal is canceled!)*

#### Step 2: Reset the Safety Interlock
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_capstone emergency_stop_client RESET
```

#### Step 3: Resume Normal Operations
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_capstone emergency_stop_client RESUME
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

Before viewing the full reference solutions below, attempt to solve these practice exercises independently:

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

---

## 🧩 Questions and Solutions

### Question 1: Autonomous Safety Watchdog Node
**Task:** Build an automated watchdog that halts the delivery robot when the battery drops critically low.

### Solution 1: Capstone Safety Watchdog (`solutions/safety_watchdog_node.py` & `.cpp`)

#### Python Implementation (`solutions/safety_watchdog_node.py`)
```python
#!/usr/bin/env python3
"""
Solution to Lesson 10 Capstone Challenge:
Autonomous Safety Watchdog Node.
Monitors /robot/status telemetry and triggers emergency stop
if battery drops below safety threshold (e.g. 20%) or anomalous state occurs.
"""

import rclpy
from rclpy.node import Node
from rclpy.qos import QoSProfile, QoSDurabilityPolicy, QoSReliabilityPolicy
from ros2_learning_interfaces.msg import RobotStatus
from ros2_learning_interfaces.srv import SetRobotMode


class CapstoneSafetyWatchdog(Node):
    def __init__(self, critical_battery: float = 20.0):
        super().__init__('capstone_safety_watchdog')
        self.critical_battery = critical_battery
        self.e_stop_sent = False

        status_qos = QoSProfile(
            depth=1,
            durability=QoSDurabilityPolicy.TRANSIENT_LOCAL,
            reliability=QoSReliabilityPolicy.RELIABLE
        )
        self.sub = self.create_subscription(
            RobotStatus,
            '/robot/status',
            self._status_cb,
            status_qos
        )
        self.cli_estop = self.create_client(SetRobotMode, '/robot/set_mode')
        self.get_logger().info(f"Safety Watchdog active. Critical battery threshold: {self.critical_battery}%")

    def _status_cb(self, msg: RobotStatus):
        if msg.battery_percentage <= self.critical_battery and not self.e_stop_sent and not msg.emergency_stop:
            self.get_logger().error(
                f"[WATCHDOG] Battery critically low ({msg.battery_percentage:.1f}%)! Enforcing EMERGENCY STOP!"
            )
            self._trigger_estop()

    def _trigger_estop(self):
        if not self.cli_estop.wait_for_service(timeout_sec=2.0):
            return

        req = SetRobotMode.Request()
        req.mode = 'EMERGENCY_STOP'
        self.e_stop_sent = True
        future = self.cli_estop.call_async(req)
        future.add_done_callback(self._estop_response)

    def _estop_response(self, future):
        res = future.result()
        if res and res.success:
            self.get_logger().warn(f"[WATCHDOG CONFIRMED] Robot halted: {res.message}")


def main(args=None):
    rclpy.init(args=args)
    node = CapstoneSafetyWatchdog()
    try:
        rclpy.spin(node)
    except KeyboardInterrupt:
        pass
    finally:
        node.destroy_node()
        if rclpy.ok():
            rclpy.shutdown()


if __name__ == '__main__':
    main()
```

#### C++ Header (`include/ros2_learning_capstone/safety_watchdog_node.hpp`)
```cpp
#pragma once

#include <chrono>
#include <memory>

#include "rclcpp/rclcpp.hpp"
#include "ros2_learning_interfaces/msg/robot_status.hpp"
#include "ros2_learning_interfaces/srv/set_robot_mode.hpp"

namespace ros2_learning_capstone
{

class CapstoneSafetyWatchdog : public rclcpp::Node
{
public:
  explicit CapstoneSafetyWatchdog(
    double critical_battery = 20.0,
    const rclcpp::NodeOptions & options = rclcpp::NodeOptions());
  virtual ~CapstoneSafetyWatchdog() = default;

private:
  void status_callback(const ros2_learning_interfaces::msg::RobotStatus::SharedPtr msg);
  void trigger_estop();

  double critical_battery_;
  bool estop_sent_;
  rclcpp::Subscription<ros2_learning_interfaces::msg::RobotStatus>::SharedPtr sub_;
  rclcpp::Client<ros2_learning_interfaces::srv::SetRobotMode>::SharedPtr cli_estop_;
};

}  // namespace ros2_learning_capstone
```

#### C++ Implementation (`solutions/safety_watchdog_node.cpp`)
```cpp
/**
 * Solution to Lesson 10 Capstone Challenge:
 * Autonomous Safety Watchdog Node (C++).
 * Monitors /robot/status telemetry and triggers emergency stop
 * if battery drops below safety threshold (e.g. 20%) or anomalous state occurs.
 *
 * Author: Rahul Ramasamy
 */

#include "ros2_learning_capstone/safety_watchdog_node.hpp"

using namespace std::chrono_literals;

namespace ros2_learning_capstone
{

CapstoneSafetyWatchdog::CapstoneSafetyWatchdog(
  double critical_battery,
  const rclcpp::NodeOptions & options)
: Node("capstone_safety_watchdog", options), critical_battery_(critical_battery), estop_sent_(false)
{
  rclcpp::QoS status_qos(1);
  status_qos.transient_local().reliable();
  sub_ = this->create_subscription<ros2_learning_interfaces::msg::RobotStatus>(
    "/robot/status", status_qos,
    std::bind(&CapstoneSafetyWatchdog::status_callback, this, std::placeholders::_1));

  cli_estop_ = this->create_client<ros2_learning_interfaces::srv::SetRobotMode>("/robot/set_mode");

  RCLCPP_INFO(
    this->get_logger(),
    "Safety Watchdog (C++) active. Critical battery threshold: %.1f%%",
    critical_battery_);
}

void CapstoneSafetyWatchdog::status_callback(const ros2_learning_interfaces::msg::RobotStatus::SharedPtr msg)
{
  if (msg->battery_percentage <= critical_battery_ && !estop_sent_ && !msg->emergency_stop) {
    RCLCPP_ERROR(
      this->get_logger(),
      "[WATCHDOG] Battery critically low (%.1f%%)! Enforcing EMERGENCY STOP!",
      msg->battery_percentage);
    trigger_estop();
  }
}

void CapstoneSafetyWatchdog::trigger_estop()
{
  if (!cli_estop_->wait_for_service(2s)) {
    return;
  }

  auto req = std::make_shared<ros2_learning_interfaces::srv::SetRobotMode::Request>();
  req->mode = "EMERGENCY_STOP";
  estop_sent_ = true;

  cli_estop_->async_send_request(
    req,
    [this](rclcpp::Client<ros2_learning_interfaces::srv::SetRobotMode>::SharedFuture future) {
      auto res = future.get();
      if (res && res->success) {
        RCLCPP_WARN(this->get_logger(), "[WATCHDOG CONFIRMED] Robot halted: %s", res->message.c_str());
      }
    });
}

}  // namespace ros2_learning_capstone

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<ros2_learning_capstone::CapstoneSafetyWatchdog>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
```

#### Testing the Safety Watchdog:

> **Battery Drain Rate Note:**  
> The `battery_drain_rate` parameter is scaled in percentage per second and evaluated at 2 Hz (every 0.5s). Passing `battery_drain_rate:=20.0` causes a 10% battery drop per timer tick, rapidly reaching the 20% critical safety threshold in under 4 seconds for immediate testing.

##### Terminal 1 — Option A: Launch Python Delivery Robot (Accelerated Drain)
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_capstone delivery_robot_node --ros-args -p battery_drain_rate:=20.0
```

##### Terminal 1 — Option B: Launch C++ Delivery Robot (Accelerated Drain)
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_capstone delivery_robot_node_cpp --ros-args -p battery_drain_rate:=20.0
```

##### Terminal 2 — Option A: Run Python Safety Watchdog Node
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_capstone safety_watchdog_node_py
```

##### Terminal 2 — Option B: Run C++ Safety Watchdog Node
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_capstone safety_watchdog_node_cpp
```
*(When battery drops below 20.0%, the watchdog automatically sends `EMERGENCY_STOP`, halting all robot motion.)*

---

### Question 2: Resuming an Interrupted Mission
**Answer:**
1. **Clear Interlock:** The operator must call `/robot/set_mode` with `mode: "RESET"`. Any attempt to command `RUNNING` or `RESUME` while E-stop is engaged is rejected.
2. **Post-Reset State:** The robot clears `emergency_stop = false` and transitions to `current_mode = "IDLE"`.
3. **Resume Autonomous Execution:** The operator or supervisor issues `/robot/set_mode` with `mode: "RESUME"` (or `"RUNNING"`), re-enabling motion and allowing new dispatch tasks.

---

## 🎓 Congratulations! You Have Completed Level 1: ROS 2 Fundamentals!

You have designed, implemented, built, debugged, and verified a full-scale 10-lesson curriculum in ROS 2 Humble using both **Python** and **C++**:
- Clean `ament_cmake` and `ament_cmake_python` hybrid packages.
- Zero leftover test bloat or test dependencies.
- Production-grade practices: deterministic lifecycles, coordinate transforms, multi-threaded action servers, dynamic parameters, and robust safety interlocks.

- ⬅️ **Previous Lesson:** [Lesson 09: Managed Lifecycle Nodes](../ros2_learning_lifecycle/README.md)
- 🏠 **Curriculum Home:** [Master README](../master_readme.md)
