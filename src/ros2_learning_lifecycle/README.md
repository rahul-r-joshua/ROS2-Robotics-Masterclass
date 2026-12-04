# Lesson 09: Managed Lifecycle Nodes and Deterministic State Machines

**Author:** Rahul Ramasamy  
- **GitHub:** [https://github.com/rahul-r-joshua](https://github.com/rahul-r-joshua)  
- **Portfolio:** [https://rahul-r-joshua.github.io/portfolio/](https://rahul-r-joshua.github.io/portfolio/)  
- **LinkedIn:** [https://www.linkedin.com/in/rahul-ramasamy-in/](https://www.linkedin.com/in/rahul-ramasamy-in/)  
- **Email:** [rahul.r.joshua123@gmail.com](mailto:rahul.r.joshua123@gmail.com)  

<div align="center">
  <img src="../../assets/gifs/lesson09_lifecycle_determinism_hd.gif" alt="Lesson 09 Managed Lifecycle Demonstration" width="100%"/>
</div>

---

## 🎯 Learning Objectives

By the end of this lesson, you will be able to:
1. Explain why standard unmanaged ROS 2 nodes can cause dangerous race conditions during robot boot sequences.
2. Master the complete ROS 2 Lifecycle State Machine: **Unconfigured**, **Inactive**, **Active**, and **Finalized**.
3. Implement managed `LifecycleNode` instances in both **Python** (`rclpy.lifecycle`) and **C++** (`rclcpp_lifecycle`).
4. Utilize a `LifecyclePublisher` that automatically gates message transmission based on node state.
5. Command lifecycle state transitions interactively via the ROS 2 CLI (`ros2 lifecycle set`).
6. Build programmatic lifecycle supervisors (`LifecycleManagerNode`) to orchestrate multi-node state progressions.
7. Execute the complete lifecycle teardown chain: `deactivate` -> `cleanup` -> `shutdown`.

---

## 🧠 Concepts

- **Standard Node:** A node whose execution loop, publishers, and callbacks start immediately upon process instantiation.
- **Lifecycle Node (`LifecycleNode`):** A node that implements deterministic state machine callbacks (`on_configure`, `on_activate`, `on_deactivate`, `on_cleanup`, `on_shutdown`).
- **Primary States:**
  - **Unconfigured (`1`):** The node is instantiated, but heavy computational or hardware resources (sockets, serial ports, memory buffers) are not yet allocated.
  - **Inactive (`2`):** Resources, publishers, and timers are created and configured, but data transmission and motor actuation are strictly paused.
  - **Active (`3`):** The node is fully operational; publishers transmit data and processing loops execute.
  - **Finalized (`4`):** The node has shut down and will be destroyed cleanly.
- **Transition States:** Intermediate states (`Configuring`, `Activating`, `Deactivating`, `CleaningUp`, `ShuttingDown`) entered while callbacks are executing.
- **Lifecycle Publisher:** A specialized publisher that buffers or drops messages unless the node is in the `Active` state.

---

## 🏗️ Architecture & State Machine Diagram

```mermaid
stateDiagram-v2
    [*] --> Unconfigured: Node Instantiation
    Unconfigured --> Inactive: CONFIGURE (allocate resources)
    Inactive --> Active: ACTIVATE (start data flow)
    Active --> Inactive: DEACTIVATE (pause data flow)
    Inactive --> Unconfigured: CLEANUP (release resources)
    Unconfigured --> Finalized: SHUTDOWN
    Inactive --> Finalized: SHUTDOWN
    Active --> Finalized: SHUTDOWN
    Finalized --> [*]
```

---

## 🔍 Stage 1: Prerequisite Verification

Verify that ROS 2 Humble and lifecycle packages are available:

```bash
source /opt/ros/humble/setup.bash
echo "ROS Distro: $ROS_DISTRO"
ros2 pkg list | grep -E "lifecycle_msgs|ros2lifecycle|rclcpp_lifecycle"
```
*What this checks:* Confirms ROS 2 Humble is loaded and verifies that the lifecycle message types, CLI tool (`ros2lifecycle`), and C++ lifecycle library are installed.

*Expected Output:* Prints your ROS distro and the three matching lifecycle packages:
```text
ROS Distro: humble
lifecycle_msgs
rclcpp_lifecycle
ros2lifecycle
```

---

## 📁 Stage 2: Package Creation & Directory Setup

Initialize package using `ament_cmake` in `~/ros2_basics_ws/src`:

```bash
source /opt/ros/humble/setup.bash
cd ~/ros2_basics_ws/src
ros2 pkg create --build-type ament_cmake ros2_learning_lifecycle --dependencies rclcpp rclcpp_lifecycle rclpy lifecycle_msgs std_msgs
```
*What this runs:* Creates the `ros2_learning_lifecycle` package folder with `package.xml`, `CMakeLists.txt`, `src/`, and `include/` directories pre-configured for lifecycle nodes.

*Expected Output:* Prints the package setup summary and lists the generated folders/files:
```text
going to create a new package
package name: ros2_learning_lifecycle
...
creating folder ./ros2_learning_lifecycle
creating ./ros2_learning_lifecycle/package.xml
creating ./ros2_learning_lifecycle/CMakeLists.txt
```

Ensure all required subdirectories exist:

```bash
cd ~/ros2_basics_ws/src/ros2_learning_lifecycle
mkdir -p include/ros2_learning_lifecycle
mkdir -p launch
mkdir -p ros2_learning_lifecycle
mkdir -p src
mkdir -p solutions
```

### Target File Inventory
```
ros2_learning_lifecycle/
├── CMakeLists.txt
├── package.xml
├── README.md
├── launch/
│   ├── lifecycle_demo.launch.py
│   └── lifecycle_cpp_demo.launch.py
├── include/
│   └── ros2_learning_lifecycle/
│       ├── lifecycle_sensor_node.hpp
│       ├── lifecycle_manager_node.hpp
│       └── automated_lifecycle_manager.hpp
├── ros2_learning_lifecycle/
│   ├── __init__.py
│   ├── lifecycle_sensor_node.py
│   └── lifecycle_manager_node.py
├── src/
│   ├── lifecycle_sensor_node.cpp
│   └── lifecycle_manager_node.cpp
└── solutions/
    ├── README.md
    ├── automated_lifecycle_manager.py
    └── automated_lifecycle_manager.cpp
```

---

## ✍️ Stage 3: Step-by-Step File Creation (Source Files First)

Follow the beginner hands-on workflow: create all source files and launch files first using `touch`, open with `gedit` (or your preferred editor), paste the complete code, and save. Package metadata (`package.xml` and `CMakeLists.txt`) is documented at the very end of this stage.

---

### Step 3.1: Python Package Init (`ros2_learning_lifecycle/__init__.py`)
- **Purpose:** Marks the directory as an importable Python module.
- **Terminal:**
  ```bash
  cd ~/ros2_basics_ws/src/ros2_learning_lifecycle
  touch ros2_learning_lifecycle/__init__.py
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

### Step 3.2: Python Lifecycle Sensor Node (`ros2_learning_lifecycle/lifecycle_sensor_node.py`)
- **Purpose:** Implements a managed sensor node in Python using `rclpy.lifecycle.LifecycleNode`. Sensor telemetry only transmits when the node is in the `ACTIVE` state.
- **Terminal:**
  ```bash
  cd ~/ros2_basics_ws/src/ros2_learning_lifecycle/ros2_learning_lifecycle
  touch lifecycle_sensor_node.py
  chmod +x lifecycle_sensor_node.py
  gedit lifecycle_sensor_node.py &
  ```
- **File Content:**
  ```python
  #!/usr/bin/env python3
  """
  Lesson 09: Lifecycle Sensor Node
  Implements a managed sensor node using rclpy.lifecycle.LifecycleNode.
  Demonstrates transitions between:
  - unconfigured
  - inactive
  - active
  - finalized
  The node ONLY transmits sensor data when in the ACTIVE state.

  Author: Rahul Ramasamy
  Email: rahul.r.joshua123@gmail.com
  GitHub: https://github.com/rahul-r-joshua
  Portfolio: https://rahul-r-joshua.github.io/portfolio/
  """

  import rclpy
  from rclpy.executors import ExternalShutdownException
  from rclpy.lifecycle import LifecycleNode, LifecycleState, TransitionCallbackReturn
  from std_msgs.msg import String


  class LifecycleSensorNode(LifecycleNode):
      def __init__(self):
          super().__init__('lifecycle_sensor_node')
          self.pub = None
          self.timer = None
          self.reading_count = 0
          self.get_logger().info("LifecycleSensorNode constructed. Current State: [UNCONFIGURED]")

      def on_configure(self, state: LifecycleState) -> TransitionCallbackReturn:
          """Allocate resources, publishers, and parameters."""
          self.get_logger().info(f"on_configure() callback called from state: [{state.label}]")
          
          # Create lifecycle publisher (inactive by default)
          self.pub = self.create_lifecycle_publisher(String, 'lifecycle_sensor/readings', 10)
          
          # Create timer (fires every 1.0s, but only publishes if active)
          self.timer = self.create_timer(1.0, self._timer_callback)
          
          self.get_logger().info("Configuration complete. Transitioning to [INACTIVE].")
          return TransitionCallbackReturn.SUCCESS

      def on_activate(self, state: LifecycleState) -> TransitionCallbackReturn:
          """Activate publishers and begin active hardware execution."""
          self.get_logger().info(f"on_activate() callback called from state: [{state.label}]")
          self.get_logger().info("Starting sensor data acquisition! State is now [ACTIVE].")
          return super().on_activate(state)

      def on_deactivate(self, state: LifecycleState) -> TransitionCallbackReturn:
          """Pause execution and silence publishers."""
          self.get_logger().info(f"on_deactivate() callback called from state: [{state.label}]")
          self.get_logger().info("Stopping sensor data transmission. State is now [INACTIVE].")
          return super().on_deactivate(state)

      def on_cleanup(self, state: LifecycleState) -> TransitionCallbackReturn:
          """Release allocated resources, destroying publishers and timers."""
          self.get_logger().info(f"on_cleanup() callback called from state: [{state.label}]")
          if self.timer:
              self.destroy_timer(self.timer)
              self.timer = None
          if self.pub:
              self.destroy_lifecycle_publisher(self.pub)
              self.pub = None
          self.get_logger().info("Cleanup complete. Node reset to [UNCONFIGURED].")
          return TransitionCallbackReturn.SUCCESS

      def on_shutdown(self, state: LifecycleState) -> TransitionCallbackReturn:
          """Final shutdown handler."""
          self.get_logger().info(f"on_shutdown() callback called from state: [{state.label}]. Finalizing.")
          if self.timer:
              self.destroy_timer(self.timer)
              self.timer = None
          if self.pub:
              self.destroy_lifecycle_publisher(self.pub)
              self.pub = None
          return super().on_shutdown(state)

      def _timer_callback(self):
          # In ROS 2 Lifecycle, LifecyclePublisher automatically silences messages if not active,
          # but we also explicitly check is_activated for clear educational visibility.
          if self.pub is not None and self.pub.is_activated:
              self.reading_count += 1
              msg = String()
              msg.data = f"Sensor Laser Scan Data #{self.reading_count} - Range: 2.85m"
              self.pub.publish(msg)
              self.get_logger().info(f"[ACTIVE PUBLISH] {msg.data}")
          else:
              self.get_logger().debug("Timer ticked, but publisher is INACTIVE. Suppressing output.")


  def main(args=None):
      rclpy.init(args=args)
      node = LifecycleSensorNode()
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

### Step 3.3: Python Lifecycle Manager Node (`ros2_learning_lifecycle/lifecycle_manager_node.py`)
- **Purpose:** Programmatically orchestrates the lifecycle state transitions of `lifecycle_sensor_node` via `lifecycle_msgs/srv/ChangeState`.
- **Terminal:**
  ```bash
  cd ~/ros2_basics_ws/src/ros2_learning_lifecycle/ros2_learning_lifecycle
  touch lifecycle_manager_node.py
  chmod +x lifecycle_manager_node.py
  gedit lifecycle_manager_node.py &
  ```
- **File Content:**
  ```python
  #!/usr/bin/env python3
  """
  Lesson 09: Lifecycle Manager Node
  Programmatically orchestrates the lifecycle state machine of 'lifecycle_sensor_node'
  via standard ROS 2 lifecycle services:
  - configure (transition id: 1)
  - activate  (transition id: 3)
  - deactivate (transition id: 4)
  - cleanup   (transition id: 2)

  Author: Rahul Ramasamy
  Email: rahul.r.joshua123@gmail.com
  GitHub: https://github.com/rahul-r-joshua
  Portfolio: https://rahul-r-joshua.github.io/portfolio/
  """

  import time
  import rclpy
  from rclpy.executors import ExternalShutdownException
  from rclpy.node import Node
  from lifecycle_msgs.srv import ChangeState, GetState
  from lifecycle_msgs.msg import Transition


  class LifecycleManagerNode(Node):
      def __init__(self, target_node: str = 'lifecycle_sensor_node'):
          super().__init__('lifecycle_manager_node')
          self.target = target_node

          self.change_state_cli = self.create_client(ChangeState, f'/{self.target}/change_state')
          self.get_state_cli = self.create_client(GetState, f'/{self.target}/get_state')
          self.get_logger().info(f"LifecycleManagerNode initialized targeting '/{self.target}'.")

      def wait_for_services(self, timeout: float = 5.0) -> bool:
          if not self.change_state_cli.wait_for_service(timeout_sec=timeout):
              self.get_logger().error(f"Service /{self.target}/change_state unavailable!")
              return False
          if not self.get_state_cli.wait_for_service(timeout_sec=timeout):
              self.get_logger().error(f"Service /{self.target}/get_state unavailable!")
              return False
          return True

      def get_current_state(self) -> str:
          req = GetState.Request()
          future = self.get_state_cli.call_async(req)
          rclpy.spin_until_future_complete(self, future)
          res = future.result()
          return res.current_state.label if res else "UNKNOWN"

      def trigger_transition(self, transition_id: int, label: str):
          self.get_logger().info(f"Triggering transition '{label}' (id={transition_id})...")
          req = ChangeState.Request()
          req.transition.id = transition_id
          future = self.change_state_cli.call_async(req)
          rclpy.spin_until_future_complete(self, future)
          res = future.result()
          if res and res.success:
              self.get_logger().info(f"[SUCCESS] Node '{self.target}' is now [{self.get_current_state()}].")
          else:
              self.get_logger().error(f"[FAILED] Transition '{label}' rejected!")

      def run_managed_lifecycle_demo(self):
          self.get_logger().info("==================================================")
          self.get_logger().info("Beginning Automated Lifecycle Demonstration")
          self.get_logger().info(f"Initial State: [{self.get_current_state()}]")
          self.get_logger().info("==================================================")

          # 1. Configure
          time.sleep(1.0)
          self.trigger_transition(Transition.TRANSITION_CONFIGURE, "CONFIGURE")

          # 2. Activate
          time.sleep(1.0)
          self.trigger_transition(Transition.TRANSITION_ACTIVATE, "ACTIVATE")

          # Let it publish actively for 4 seconds
          self.get_logger().info("Sensor is ACTIVE. Gathering telemetry for 4 seconds...")
          time.sleep(4.0)

          # 3. Deactivate
          self.trigger_transition(Transition.TRANSITION_DEACTIVATE, "DEACTIVATE")
          self.get_logger().info("Sensor is INACTIVE. Telemetry paused for 2 seconds...")
          time.sleep(2.0)

          # 4. Cleanup
          self.trigger_transition(Transition.TRANSITION_CLEANUP, "CLEANUP")
          self.get_logger().info("Demo finished. Sensor reset to UNCONFIGURED.")


  def main(args=None):
      rclpy.init(args=args)
      manager = LifecycleManagerNode()
      try:
          if manager.wait_for_services():
              manager.run_managed_lifecycle_demo()
      except (KeyboardInterrupt, ExternalShutdownException):
          pass
      finally:
          manager.destroy_node()
          if rclpy.ok():
              rclpy.shutdown()


  if __name__ == '__main__':
      main()
  ```

---

### Step 3.4: C++ Lifecycle Sensor Node Header (`include/ros2_learning_lifecycle/lifecycle_sensor_node.hpp`)
- **Purpose:** Declares the `LifecycleSensorNode` class extending `rclcpp_lifecycle::LifecycleNode`, declaring state transition callbacks and lifecycle publisher members.
- **Terminal:**
  ```bash
  cd ~/ros2_basics_ws/src/ros2_learning_lifecycle/include/ros2_learning_lifecycle
  touch lifecycle_sensor_node.hpp
  gedit lifecycle_sensor_node.hpp &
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
  #include <utility>

  #include "rclcpp/rclcpp.hpp"
  #include "rclcpp_lifecycle/lifecycle_node.hpp"
  #include "rclcpp_lifecycle/lifecycle_publisher.hpp"
  #include "std_msgs/msg/string.hpp"

  namespace ros2_learning_lifecycle
  {

  using CallbackReturn = rclcpp_lifecycle::node_interfaces::LifecycleNodeInterface::CallbackReturn;

  class LifecycleSensorNode : public rclcpp_lifecycle::LifecycleNode
  {
  public:
    explicit LifecycleSensorNode(const rclcpp::NodeOptions & options = rclcpp::NodeOptions());
    virtual ~LifecycleSensorNode() = default;

    CallbackReturn on_configure(const rclcpp_lifecycle::State & state) override;
    CallbackReturn on_activate(const rclcpp_lifecycle::State & state) override;
    CallbackReturn on_deactivate(const rclcpp_lifecycle::State & state) override;
    CallbackReturn on_cleanup(const rclcpp_lifecycle::State & state) override;
    CallbackReturn on_shutdown(const rclcpp_lifecycle::State & state) override;

  private:
    void timer_callback();

    size_t reading_count_;
    std::shared_ptr<rclcpp_lifecycle::LifecyclePublisher<std_msgs::msg::String>> pub_;
    rclcpp::TimerBase::SharedPtr timer_;
  };

  }  // namespace ros2_learning_lifecycle
  ```

---

### Step 3.5: C++ Lifecycle Sensor Node Implementation (`src/lifecycle_sensor_node.cpp`)
- **Purpose:** Implements the managed sensor node in C++ using `rclcpp_lifecycle::LifecycleNode` and `rclcpp_lifecycle::LifecyclePublisher`. Sensor telemetry only transmits when the node is in the `ACTIVE` state.
- **Terminal:**
  ```bash
  cd ~/ros2_basics_ws/src/ros2_learning_lifecycle/src
  touch lifecycle_sensor_node.cpp
  gedit lifecycle_sensor_node.cpp &
  ```
- **File Content:**
  ```cpp
  /**
   * Lesson 09: Lifecycle Sensor Node (C++)
   * Implements a managed sensor node using rclcpp_lifecycle::LifecycleNode.
   * Demonstrates transitions between:
   * - unconfigured
   * - inactive
   * - active
   * - finalized
   * The node ONLY transmits sensor data when in the ACTIVE state.
   *
   * Author: Rahul Ramasamy
   * Email: rahul.r.joshua123@gmail.com
   * GitHub: https://github.com/rahul-r-joshua
   * Portfolio: https://rahul-r-joshua.github.io/portfolio/
   */

  #include "ros2_learning_lifecycle/lifecycle_sensor_node.hpp"

  namespace ros2_learning_lifecycle
  {

  LifecycleSensorNode::LifecycleSensorNode(const rclcpp::NodeOptions & options)
  : rclcpp_lifecycle::LifecycleNode("lifecycle_sensor_node", options), reading_count_(0)
  {
    RCLCPP_INFO(this->get_logger(), "LifecycleSensorNode constructed. Current State: [UNCONFIGURED]");
  }

  CallbackReturn LifecycleSensorNode::on_configure(const rclcpp_lifecycle::State & state)
  {
    RCLCPP_INFO(
      this->get_logger(),
      "on_configure() callback called from state: [%s]",
      state.label().c_str());

    // Create lifecycle publisher (inactive by default)
    pub_ = this->create_publisher<std_msgs::msg::String>("lifecycle_sensor/readings", 10);

    // Create wall timer (fires every 1.0s, but only publishes if active)
    timer_ = this->create_wall_timer(
      std::chrono::seconds(1),
      std::bind(&LifecycleSensorNode::timer_callback, this));

    RCLCPP_INFO(this->get_logger(), "Configuration complete. Transitioning to [INACTIVE].");
    return CallbackReturn::SUCCESS;
  }

  CallbackReturn LifecycleSensorNode::on_activate(const rclcpp_lifecycle::State & state)
  {
    RCLCPP_INFO(
      this->get_logger(),
      "on_activate() callback called from state: [%s]",
      state.label().c_str());

    if (pub_) {
      pub_->on_activate();
    }

    RCLCPP_INFO(this->get_logger(), "Starting sensor data acquisition! State is now [ACTIVE].");
    return CallbackReturn::SUCCESS;
  }

  CallbackReturn LifecycleSensorNode::on_deactivate(const rclcpp_lifecycle::State & state)
  {
    RCLCPP_INFO(
      this->get_logger(),
      "on_deactivate() callback called from state: [%s]",
      state.label().c_str());

    if (pub_) {
      pub_->on_deactivate();
    }

    RCLCPP_INFO(this->get_logger(), "Stopping sensor data transmission. State is now [INACTIVE].");
    return CallbackReturn::SUCCESS;
  }

  CallbackReturn LifecycleSensorNode::on_cleanup(const rclcpp_lifecycle::State & state)
  {
    RCLCPP_INFO(
      this->get_logger(),
      "on_cleanup() callback called from state: [%s]",
      state.label().c_str());

    timer_.reset();
    pub_.reset();

    RCLCPP_INFO(this->get_logger(), "Cleanup complete. Node reset to [UNCONFIGURED].");
    return CallbackReturn::SUCCESS;
  }

  CallbackReturn LifecycleSensorNode::on_shutdown(const rclcpp_lifecycle::State & state)
  {
    RCLCPP_INFO(
      this->get_logger(),
      "on_shutdown() callback called from state: [%s]. Finalizing.",
      state.label().c_str());

    timer_.reset();
    pub_.reset();

    return CallbackReturn::SUCCESS;
  }

  void LifecycleSensorNode::timer_callback()
  {
    if (pub_ && pub_->is_activated()) {
      reading_count_++;
      auto msg = std::make_unique<std_msgs::msg::String>();
      msg->data = "Sensor Laser Scan Data #" + std::to_string(reading_count_) + " - Range: 2.85m";
      RCLCPP_INFO(this->get_logger(), "[ACTIVE PUBLISH] %s", msg->data.c_str());
      pub_->publish(std::move(msg));
    } else {
      RCLCPP_DEBUG(this->get_logger(), "Timer ticked, but publisher is INACTIVE. Suppressing output.");
    }
  }

  }  // namespace ros2_learning_lifecycle

  int main(int argc, char ** argv)
  {
    rclcpp::init(argc, argv);
    auto node = std::make_shared<ros2_learning_lifecycle::LifecycleSensorNode>();
    rclcpp::spin(node->get_node_base_interface());
    rclcpp::shutdown();
    return 0;
  }
  ```

---

### Step 3.6: C++ Lifecycle Manager Node Header (`include/ros2_learning_lifecycle/lifecycle_manager_node.hpp`)
- **Purpose:** Declares the `LifecycleManagerNode` supervisor class with lifecycle service clients (`ChangeState` and `GetState`).
- **Terminal:**
  ```bash
  cd ~/ros2_basics_ws/src/ros2_learning_lifecycle/include/ros2_learning_lifecycle
  touch lifecycle_manager_node.hpp
  gedit lifecycle_manager_node.hpp &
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
  #include "lifecycle_msgs/srv/change_state.hpp"
  #include "lifecycle_msgs/srv/get_state.hpp"
  #include "lifecycle_msgs/msg/transition.hpp"

  namespace ros2_learning_lifecycle
  {

  class LifecycleManagerNode : public rclcpp::Node
  {
  public:
    explicit LifecycleManagerNode(
      const std::string & target_node = "lifecycle_sensor_node",
      const rclcpp::NodeOptions & options = rclcpp::NodeOptions());
    virtual ~LifecycleManagerNode() = default;

    bool wait_for_services(std::chrono::seconds timeout = std::chrono::seconds(5));
    std::string get_current_state();
    bool trigger_transition(uint8_t transition_id, const std::string & label);
    void run_managed_lifecycle_demo();

  private:
    std::string target_;
    rclcpp::Client<lifecycle_msgs::srv::ChangeState>::SharedPtr change_state_cli_;
    rclcpp::Client<lifecycle_msgs::srv::GetState>::SharedPtr get_state_cli_;
  };

  }  // namespace ros2_learning_lifecycle
  ```

---

### Step 3.7: C++ Lifecycle Manager Node Implementation (`src/lifecycle_manager_node.cpp`)
- **Purpose:** Programmatically orchestrates the lifecycle state machine of `lifecycle_sensor_node` using C++ `rclcpp::Client`.
- **Terminal:**
  ```bash
  cd ~/ros2_basics_ws/src/ros2_learning_lifecycle/src
  touch lifecycle_manager_node.cpp
  gedit lifecycle_manager_node.cpp &
  ```
- **File Content:**
  ```cpp
  /**
   * Lesson 09: Lifecycle Manager Node (C++)
   * Programmatically orchestrates the lifecycle state machine of 'lifecycle_sensor_node'
   * via standard ROS 2 lifecycle services:
   * - configure (transition id: 1)
   * - activate  (transition id: 3)
   * - deactivate (transition id: 4)
   * - cleanup   (transition id: 2)
   *
   * Author: Rahul Ramasamy
   * Email: rahul.r.joshua123@gmail.com
   * GitHub: https://github.com/rahul-r-joshua
   * Portfolio: https://rahul-r-joshua.github.io/portfolio/
   */

  #include <thread>
  #include "ros2_learning_lifecycle/lifecycle_manager_node.hpp"

  using namespace std::chrono_literals;

  namespace ros2_learning_lifecycle
  {

  LifecycleManagerNode::LifecycleManagerNode(
    const std::string & target_node,
    const rclcpp::NodeOptions & options)
  : Node("lifecycle_manager_node", options), target_(target_node)
  {
    change_state_cli_ = this->create_client<lifecycle_msgs::srv::ChangeState>(
      "/" + target_ + "/change_state");
    get_state_cli_ = this->create_client<lifecycle_msgs::srv::GetState>(
      "/" + target_ + "/get_state");

    RCLCPP_INFO(this->get_logger(), "LifecycleManagerNode (C++) initialized targeting '/%s'.", target_.c_str());
  }

  bool LifecycleManagerNode::wait_for_services(std::chrono::seconds timeout)
  {
    if (!change_state_cli_->wait_for_service(timeout)) {
      RCLCPP_ERROR(this->get_logger(), "Service /%s/change_state unavailable!", target_.c_str());
      return false;
    }
    if (!get_state_cli_->wait_for_service(timeout)) {
      RCLCPP_ERROR(this->get_logger(), "Service /%s/get_state unavailable!", target_.c_str());
      return false;
    }
    return true;
  }

  std::string LifecycleManagerNode::get_current_state()
  {
    auto req = std::make_shared<lifecycle_msgs::srv::GetState::Request>();
    auto future = get_state_cli_->async_send_request(req);
    if (rclcpp::spin_until_future_complete(this->get_node_base_interface(), future) ==
      rclcpp::FutureReturnCode::SUCCESS)
    {
      return future.get()->current_state.label;
    }
    return "UNKNOWN";
  }

  bool LifecycleManagerNode::trigger_transition(uint8_t transition_id, const std::string & label)
  {
    RCLCPP_INFO(this->get_logger(), "Triggering transition '%s' (id=%u)...", label.c_str(), transition_id);
    auto req = std::make_shared<lifecycle_msgs::srv::ChangeState::Request>();
    req->transition.id = transition_id;

    auto future = change_state_cli_->async_send_request(req);
    if (rclcpp::spin_until_future_complete(this->get_node_base_interface(), future) ==
      rclcpp::FutureReturnCode::SUCCESS)
    {
      auto res = future.get();
      if (res->success) {
        RCLCPP_INFO(
          this->get_logger(),
          "[SUCCESS] Node '%s' is now [%s].",
          target_.c_str(),
          get_current_state().c_str());
        return true;
      }
    }
    RCLCPP_ERROR(this->get_logger(), "[FAILED] Transition '%s' rejected!", label.c_str());
    return false;
  }

  void LifecycleManagerNode::run_managed_lifecycle_demo()
  {
    RCLCPP_INFO(this->get_logger(), "==================================================");
    RCLCPP_INFO(this->get_logger(), "Beginning Automated Lifecycle Demonstration (C++)");
    RCLCPP_INFO(this->get_logger(), "Initial State: [%s]", get_current_state().c_str());
    RCLCPP_INFO(this->get_logger(), "==================================================");

    // 1. Configure
    std::this_thread::sleep_for(1s);
    trigger_transition(lifecycle_msgs::msg::Transition::TRANSITION_CONFIGURE, "CONFIGURE");

    // 2. Activate
    std::this_thread::sleep_for(1s);
    trigger_transition(lifecycle_msgs::msg::Transition::TRANSITION_ACTIVATE, "ACTIVATE");

    // Let it publish actively for 4 seconds
    RCLCPP_INFO(this->get_logger(), "Sensor is ACTIVE. Gathering telemetry for 4 seconds...");
    std::this_thread::sleep_for(4s);

    // 3. Deactivate
    trigger_transition(lifecycle_msgs::msg::Transition::TRANSITION_DEACTIVATE, "DEACTIVATE");
    RCLCPP_INFO(this->get_logger(), "Sensor is INACTIVE. Telemetry paused for 2 seconds...");
    std::this_thread::sleep_for(2s);

    // 4. Cleanup
    trigger_transition(lifecycle_msgs::msg::Transition::TRANSITION_CLEANUP, "CLEANUP");
    RCLCPP_INFO(this->get_logger(), "Demo finished. Sensor reset to UNCONFIGURED.");
  }

  }  // namespace ros2_learning_lifecycle

  int main(int argc, char ** argv)
  {
    rclcpp::init(argc, argv);
    auto manager = std::make_shared<ros2_learning_lifecycle::LifecycleManagerNode>();
    if (manager->wait_for_services()) {
      manager->run_managed_lifecycle_demo();
    }
    rclcpp::shutdown();
    return 0;
  }
  ```

---

### Step 3.8: Launch Files (`launch/lifecycle_demo.launch.py` & `launch/lifecycle_cpp_demo.launch.py`)

> [!NOTE]
> **Understanding Lifecycle Node Initialization in Launch Files:**
> When launched via ROS 2 launch files, a `LifecycleNode` action spawns the process into the **`unconfigured [1]`** state by default. The node will NOT begin publishing telemetry or processing sensor data until an external supervisor, CLI command, or launch event transitions it to `active [3]`.
>
> If you wish to have a launch file automatically configure and activate a lifecycle node at startup without manual CLI intervention, you can use launch event handlers (`EmitEvent` with `ChangeState` and `OnStateTransition`). See the auto-transition example below.

#### Python Launch File (`launch/lifecycle_demo.launch.py`):
- **Terminal:**
  ```bash
  cd ~/ros2_basics_ws/src/ros2_learning_lifecycle/launch
  touch lifecycle_demo.launch.py
  chmod +x lifecycle_demo.launch.py
  gedit lifecycle_demo.launch.py &
  ```
- **Code (`lifecycle_demo.launch.py`):**
```python
"""
Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
"""

from launch import LaunchDescription
from launch_ros.actions import LifecycleNode


def generate_launch_description():
    return LaunchDescription([
        LifecycleNode(
            package='ros2_learning_lifecycle',
            executable='lifecycle_sensor_node',
            name='lifecycle_sensor_node',
            namespace='',
            output='screen'
        )
    ])
```

#### C++ Launch File (`launch/lifecycle_cpp_demo.launch.py`):
- **Terminal:**
  ```bash
  cd ~/ros2_basics_ws/src/ros2_learning_lifecycle/launch
  touch lifecycle_cpp_demo.launch.py
  chmod +x lifecycle_cpp_demo.launch.py
  gedit lifecycle_cpp_demo.launch.py &
  ```
- **Code (`lifecycle_cpp_demo.launch.py`):**
```python
"""
Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
"""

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
```

#### Optional: Automated Transition via Launch (`EmitEvent` Example)
To have a launch file automatically boot the node straight to `active`, combine `EmitEvent` and `OnStateTransition`:
```python
"""
Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
"""

import launch.events
from launch import LaunchDescription
from launch.actions import EmitEvent, RegisterEventHandler
from launch_ros.actions import LifecycleNode
from launch_ros.events.lifecycle import ChangeState
from launch_ros.event_handlers import OnStateTransition
from lifecycle_msgs.msg import Transition


def generate_launch_description():
    sensor_node = LifecycleNode(
        package='ros2_learning_lifecycle',
        executable='lifecycle_sensor_node_cpp',
        name='lifecycle_sensor_node',
        namespace='',
        output='screen'
    )

    # 1. Immediately request transition to CONFIGURE upon launch
    configure_event = EmitEvent(
        event=ChangeState(
            lifecycle_node_matcher=launch.events.matches_action(sensor_node),
            transition_id=Transition.TRANSITION_CONFIGURE,
        )
    )

    # 2. When INACTIVE state is reached, trigger transition to ACTIVATE
    activate_event_handler = RegisterEventHandler(
        OnStateTransition(
            target_lifecycle_node=sensor_node,
            start_state='configuring',
            goal_state='inactive',
            entities=[
                EmitEvent(
                    event=ChangeState(
                        lifecycle_node_matcher=launch.events.matches_action(sensor_node),
                        transition_id=Transition.TRANSITION_ACTIVATE,
                    )
                )
            ],
        )
    )

    return LaunchDescription([
        sensor_node,
        configure_event,
        activate_event_handler,
    ])
```

---

### Step 3.9: Package Metadata Configuration (Documented LAST!)

Now that all source code and launch files exist, configure the package build metadata.

#### 1. Package Manifest (`package.xml`)
- **Terminal:**
  ```bash
  cd ~/ros2_basics_ws/src/ros2_learning_lifecycle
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
    <name>ros2_learning_lifecycle</name>
    <version>1.0.0</version>
    <description>Lesson 09: Managed Lifecycle Nodes and Deterministic Transitions</description>
    <maintainer email="rahul.r.joshua123@gmail.com">Rahul Ramasamy</maintainer>
    <license>MIT</license>
    <author email="rahul.r.joshua123@gmail.com">Rahul Ramasamy</author>

    <buildtool_depend>ament_cmake</buildtool_depend>
    <buildtool_depend>ament_cmake_python</buildtool_depend>

    <depend>rclcpp</depend>
    <depend>rclcpp_lifecycle</depend>
    <depend>rclpy</depend>
    <depend>std_msgs</depend>
    <depend>lifecycle_msgs</depend>

    <export>
      <build_type>ament_cmake</build_type>
    </export>
  </package>
  ```

#### 2. CMake Build Configuration (`CMakeLists.txt`)
- **Terminal:**
  ```bash
  cd ~/ros2_basics_ws/src/ros2_learning_lifecycle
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
  project(ros2_learning_lifecycle)

  if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    add_compile_options(-Wall -Wextra -Wpedantic)
  endif()

  find_package(ament_cmake REQUIRED)
  find_package(ament_cmake_python REQUIRED)
  find_package(rclcpp REQUIRED)
  find_package(rclcpp_lifecycle REQUIRED)
  find_package(rclpy REQUIRED)
  find_package(std_msgs REQUIRED)
  find_package(lifecycle_msgs REQUIRED)

  include_directories(include)

  # Install Python package
  ament_python_install_package(${PROJECT_NAME})

  # Install Python node executables
  install(PROGRAMS
    ros2_learning_lifecycle/lifecycle_sensor_node.py
    DESTINATION lib/${PROJECT_NAME}
    RENAME lifecycle_sensor_node_py
  )

  install(PROGRAMS
    ros2_learning_lifecycle/lifecycle_sensor_node.py
    DESTINATION lib/${PROJECT_NAME}
    RENAME lifecycle_sensor_node
  )

  install(PROGRAMS
    ros2_learning_lifecycle/lifecycle_manager_node.py
    DESTINATION lib/${PROJECT_NAME}
    RENAME lifecycle_manager_node_py
  )

  install(PROGRAMS
    ros2_learning_lifecycle/lifecycle_manager_node.py
    DESTINATION lib/${PROJECT_NAME}
    RENAME lifecycle_manager_node
  )

  # Optional / Challenge Solutions (built automatically if solutions/ files are present)
  if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/solutions/automated_lifecycle_manager.py")
    install(PROGRAMS
      solutions/automated_lifecycle_manager.py
      DESTINATION lib/${PROJECT_NAME}
      RENAME automated_lifecycle_manager
    )
    install(PROGRAMS
      solutions/automated_lifecycle_manager.py
      DESTINATION lib/${PROJECT_NAME}
      RENAME automated_lifecycle_manager_py
    )
  endif()

  # C++ Executables
  add_executable(lifecycle_sensor_node_cpp src/lifecycle_sensor_node.cpp)
  ament_target_dependencies(lifecycle_sensor_node_cpp
    rclcpp
    rclcpp_lifecycle
    std_msgs
    lifecycle_msgs
  )

  add_executable(lifecycle_manager_node_cpp src/lifecycle_manager_node.cpp)
  ament_target_dependencies(lifecycle_manager_node_cpp
    rclcpp
    lifecycle_msgs
  )

  # Install core C++ executables
  install(TARGETS
    lifecycle_sensor_node_cpp
    lifecycle_manager_node_cpp
    DESTINATION lib/${PROJECT_NAME}
  )

  # Optional / Challenge C++ Executable
  if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/solutions/automated_lifecycle_manager.cpp")
    add_executable(automated_lifecycle_manager_cpp solutions/automated_lifecycle_manager.cpp)
    ament_target_dependencies(automated_lifecycle_manager_cpp
      rclcpp
      lifecycle_msgs
    )
    install(TARGETS
      automated_lifecycle_manager_cpp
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

Compile the package using `colcon`:

```bash
cd ~/ros2_basics_ws
source /opt/ros/humble/setup.bash
colcon build --symlink-install --packages-select ros2_learning_lifecycle
source install/setup.bash
```

---

## ▶️ Stage 5: Multi-Terminal Execution & CLI Transitions

### Option A: Interactive CLI Control

> [!CAUTION]
> **Run Only One Sensor Instance in Terminal 1**
>
> `lifecycle_sensor_node` (Python), `lifecycle_demo.launch.py`, and `lifecycle_sensor_node_cpp` (C++) all register as `/lifecycle_sensor_node`. Run **only one** of those commands in Terminal 1, and press `Ctrl+C` before switching.

#### Terminal 1 — Option A: Start Unconfigured Lifecycle Node (Python)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_lifecycle lifecycle_sensor_node
```
*What this runs:* Starts the Python managed sensor node. Because it is a `LifecycleNode`, it stays safely asleep in the `UNCONFIGURED` state and does not publish anything yet.

*Expected Output:* Prints the construction notice showing it is waiting in `[UNCONFIGURED]`:
```text
[INFO] [...] [lifecycle_sensor_node]: LifecycleSensorNode constructed. Current State: [UNCONFIGURED]
```

#### Terminal 1 — Option B: Launch the Python Demo Launch File
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 launch ros2_learning_lifecycle lifecycle_demo.launch.py
```
*What this runs:* Uses the Python launch file to start `lifecycle_sensor_node` inside a `LifecycleNode` launch container (use instead of Option A).

*Expected Output:* Shows the launch runner starting `lifecycle_sensor_node-1` in `[UNCONFIGURED]`:
```text
[INFO] [launch]: Default logging verbosity is set to INFO
[INFO] [lifecycle_sensor_node-1]: process started with pid [...]
[lifecycle_sensor_node-1] [INFO] [...] [lifecycle_sensor_node]: LifecycleSensorNode constructed. Current State: [UNCONFIGURED]
```

#### Terminal 1 — Option C: Launch the C++ Demo Launch File
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 launch ros2_learning_lifecycle lifecycle_cpp_demo.launch.py
```
*What this runs:* Starts the C++ `lifecycle_sensor_node_cpp` executable via its launch file, registered under the node name `/lifecycle_sensor_node`.

*Expected Output:* Shows the launch runner starting `lifecycle_sensor_node_cpp-1` in `[UNCONFIGURED]`:
```text
[INFO] [launch]: Default logging verbosity is set to INFO
[INFO] [lifecycle_sensor_node_cpp-1]: process started with pid [...]
[lifecycle_sensor_node_cpp-1] [INFO] [...] [lifecycle_sensor_node]: LifecycleSensorNode constructed. Current State: [UNCONFIGURED]
```

#### Terminal 1 — Option D: Start Unconfigured Lifecycle Node (C++)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_lifecycle lifecycle_sensor_node_cpp
```
*What this runs:* Runs the compiled C++ sensor node directly without a launch file (run only one Option A/B/C/D at a time).

*Expected Output:* Prints the same initial `[UNCONFIGURED]` message and waits for lifecycle commands:
```text
[INFO] [...] [lifecycle_sensor_node]: LifecycleSensorNode constructed. Current State: [UNCONFIGURED]
```

#### Terminal 2 — Echo Gated Sensor Topic
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 topic echo /lifecycle_sensor/readings
```
*What this checks:* Listens to `/lifecycle_sensor/readings` so you can watch sensor data stay silent during `unconfigured`/`inactive` and turn on automatically once you run `activate` in Terminal 3.
*(Or specify the message type to wait without warnings: `ros2 topic echo /lifecycle_sensor/readings std_msgs/msg/String`)*

*Expected Output:* Prints a waiting warning at first (normal while unconfigured!), then prints 1 Hz laser readings once Terminal 3 runs Step 3 (`activate`):
```text
# Before activate:
WARNING: topic [/lifecycle_sensor/readings] does not appear to be published yet
Could not determine the type for the passed topic

# After Step 3 (activate) in Terminal 3:
data: 'Sensor Laser Scan Data #1 - Range: 2.85m'
---
```

> [!NOTE]
> **Understanding the "Topic does not appear to be published yet" Warning**
>
> When you first run `ros2 topic echo` in Terminal 2, ROS 2 reports:
> `WARNING: topic [/lifecycle_sensor/readings] does not appear to be published yet. Could not determine the type for the passed topic.`
> **This is expected and correct behavior!** In ROS 2 Lifecycle architecture, the publisher remains dormant while in `unconfigured` / `inactive` state and does NOT advertise or send data over DDS.
> Keep Terminal 2 open. As soon as you configure and activate the node in **Terminal 3 (Steps 2 & 3)**, the topic becomes active and data immediately streams into Terminal 2!

#### Terminal 3: Query and Transition States via CLI

##### Step 1: Check Initial State
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 lifecycle get /lifecycle_sensor_node
```
*What this checks:* Asks `/lifecycle_sensor_node` what lifecycle state it is currently in before we send any transitions.

*Expected Output:* Confirms the node starts in state `1` (`unconfigured`):
```text
unconfigured [1]
```

##### Step 2: Configure the Node
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 lifecycle set /lifecycle_sensor_node configure
```
*What this runs:* Triggers `on_configure()`, creating the publisher and timer while keeping data transmission paused (`inactive [2]`).

*Expected Output:* Terminal 3 confirms the transition, while Terminal 1 logs `on_configure()`:
```text
# Terminal 3:
Transitioning successful

# Terminal 1:
[INFO] [...] [lifecycle_sensor_node]: on_configure() callback called from state: [unconfigured]
[INFO] [...] [lifecycle_sensor_node]: Configuration complete. Transitioning to [INACTIVE].
```

##### Step 3: Activate the Node
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 lifecycle set /lifecycle_sensor_node activate
```
*What this runs:* Transitions the node from `inactive` to `active`, turning on the lifecycle publisher so sensor readings start flowing at 1 Hz.

*Expected Output:* Terminal 3 prints success, Terminal 1 begins logging `[ACTIVE PUBLISH]`, and Terminal 2 begins receiving messages:
```text
# Terminal 3:
Transitioning successful

# Terminal 1:
[INFO] [...] [lifecycle_sensor_node]: on_activate() callback called from state: [inactive]
[INFO] [...] [lifecycle_sensor_node]: Starting sensor data acquisition! State is now [ACTIVE].
[INFO] [...] [lifecycle_sensor_node]: [ACTIVE PUBLISH] Sensor Laser Scan Data #1 - Range: 2.85m
```

##### Step 4: Deactivate the Node
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 lifecycle set /lifecycle_sensor_node deactivate
```
*What this runs:* Moves the node back to `inactive`, immediately silencing the sensor publisher without destroying its resources.

*Expected Output:* Terminal 3 prints success and Terminal 1 pauses publishing (Terminal 2 stops receiving new messages):
```text
# Terminal 3:
Transitioning successful

# Terminal 1:
[INFO] [...] [lifecycle_sensor_node]: on_deactivate() callback called from state: [active]
[INFO] [...] [lifecycle_sensor_node]: Stopping sensor data transmission. State is now [INACTIVE].
```

##### Step 5: Cleanup the Node
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 lifecycle set /lifecycle_sensor_node cleanup
```
*What this runs:* Triggers `on_cleanup()`, destroying the timer and publisher so the node resets cleanly to `unconfigured`.

*Expected Output:* Terminal 3 prints success and Terminal 1 confirms the reset to `[UNCONFIGURED]`:
```text
# Terminal 3:
Transitioning successful

# Terminal 1:
[INFO] [...] [lifecycle_sensor_node]: on_cleanup() callback called from state: [inactive]
[INFO] [...] [lifecycle_sensor_node]: Cleanup complete. Node reset to [UNCONFIGURED].
```

---

### Option B: Programmatic Lifecycle Demonstration

> [!CAUTION]
> **Stop Option A First**
>
> Press **`Ctrl+C`** to close the sensor node from Option A before running Option B, so `/lifecycle_sensor_node` starts cleanly in the `unconfigured` state for the manager node.

> [!NOTE]
> **Why Use a Programmatic Lifecycle Manager?**
>
> Real robot deployments do not type `ros2 lifecycle set ...` manually at boot; a supervisor node (`lifecycle_manager_node`) transitions sensor/driver nodes deterministically in sequence (`configure -> activate`) and tears them down safely on exit.

#### Terminal 1 — Option A: Launch Python Sensor Node
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_lifecycle lifecycle_sensor_node
```
*What this runs:* Starts the Python managed sensor node in Terminal 1 so the automated manager in Terminal 2 can drive its states for you.

*Expected Output:* Starts in `[UNCONFIGURED]`, then logs `on_configure()`, `on_activate()`, 4 sensor messages, `on_deactivate()`, and `on_cleanup()` as Terminal 2 runs:
```text
[INFO] [...] [lifecycle_sensor_node]: LifecycleSensorNode constructed. Current State: [UNCONFIGURED]
```

#### Terminal 1 — Option B: Launch C++ Sensor Node
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_lifecycle lifecycle_sensor_node_cpp
```
*What this runs:* Starts the C++ managed sensor node in Terminal 1 instead of Option A (works interchangeably with either Python or C++ manager).

*Expected Output:* Starts in `[UNCONFIGURED]` and prints each lifecycle callback as Terminal 2 transitions it:
```text
[INFO] [...] [lifecycle_sensor_node]: LifecycleSensorNode constructed. Current State: [UNCONFIGURED]
```

#### Terminal 2 — Option A: Run Python Lifecycle Manager
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_lifecycle lifecycle_manager_node
```
*What this runs:* Runs the Python supervisor node, which automatically commands Terminal 1 through `CONFIGURE` $\to$ `ACTIVATE` (4s run) $\to$ `DEACTIVATE` (2s pause) $\to$ `CLEANUP` and then exits.

*Expected Output:* Logs every transition step from `unconfigured` back to `unconfigured`:
```text
[INFO] [...] [lifecycle_manager_node]: LifecycleManagerNode initialized targeting '/lifecycle_sensor_node'.
[INFO] [...] [lifecycle_manager_node]: ==================================================
[INFO] [...] [lifecycle_manager_node]: Beginning Automated Lifecycle Demonstration
[INFO] [...] [lifecycle_manager_node]: Initial State: [unconfigured]
[INFO] [...] [lifecycle_manager_node]: ==================================================
[INFO] [...] [lifecycle_manager_node]: Triggering transition 'CONFIGURE' (id=1)...
[INFO] [...] [lifecycle_manager_node]: [SUCCESS] Node 'lifecycle_sensor_node' is now [inactive].
[INFO] [...] [lifecycle_manager_node]: Triggering transition 'ACTIVATE' (id=3)...
[INFO] [...] [lifecycle_manager_node]: [SUCCESS] Node 'lifecycle_sensor_node' is now [active].
[INFO] [...] [lifecycle_manager_node]: Sensor is ACTIVE. Gathering telemetry for 4 seconds...
[INFO] [...] [lifecycle_manager_node]: Triggering transition 'DEACTIVATE' (id=4)...
[INFO] [...] [lifecycle_manager_node]: [SUCCESS] Node 'lifecycle_sensor_node' is now [inactive].
[INFO] [...] [lifecycle_manager_node]: Sensor is INACTIVE. Telemetry paused for 2 seconds...
[INFO] [...] [lifecycle_manager_node]: Triggering transition 'CLEANUP' (id=2)...
[INFO] [...] [lifecycle_manager_node]: [SUCCESS] Node 'lifecycle_sensor_node' is now [unconfigured].
[INFO] [...] [lifecycle_manager_node]: Demo finished. Sensor reset to UNCONFIGURED.
```

#### Terminal 2 — Option B: Run C++ Lifecycle Manager
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_lifecycle lifecycle_manager_node_cpp
```
*What this runs:* Runs the compiled C++ supervisor node to execute the exact same automated 4-step lifecycle sequence on Terminal 1 (run instead of Option A).

*Expected Output:* Prints the C++ supervisor logs for each transition and exits cleanly:
```text
[INFO] [...] [lifecycle_manager_node]: LifecycleManagerNode (C++) initialized targeting '/lifecycle_sensor_node'.
[INFO] [...] [lifecycle_manager_node]: ==================================================
[INFO] [...] [lifecycle_manager_node]: Beginning Automated Lifecycle Demonstration (C++)
[INFO] [...] [lifecycle_manager_node]: Initial State: [unconfigured]
[INFO] [...] [lifecycle_manager_node]: ==================================================
[INFO] [...] [lifecycle_manager_node]: Triggering transition 'CONFIGURE' (id=1)...
[INFO] [...] [lifecycle_manager_node]: [SUCCESS] Node 'lifecycle_sensor_node' is now [inactive].
[INFO] [...] [lifecycle_manager_node]: Triggering transition 'ACTIVATE' (id=3)...
[INFO] [...] [lifecycle_manager_node]: [SUCCESS] Node 'lifecycle_sensor_node' is now [active].
[INFO] [...] [lifecycle_manager_node]: Sensor is ACTIVE. Gathering telemetry for 4 seconds...
[INFO] [...] [lifecycle_manager_node]: Triggering transition 'DEACTIVATE' (id=4)...
[INFO] [...] [lifecycle_manager_node]: [SUCCESS] Node 'lifecycle_sensor_node' is now [inactive].
[INFO] [...] [lifecycle_manager_node]: Sensor is INACTIVE. Telemetry paused for 2 seconds...
[INFO] [...] [lifecycle_manager_node]: Triggering transition 'CLEANUP' (id=2)...
[INFO] [...] [lifecycle_manager_node]: [SUCCESS] Node 'lifecycle_sensor_node' is now [unconfigured].
[INFO] [...] [lifecycle_manager_node]: Demo finished. Sensor reset to UNCONFIGURED.
```

---

## ⚠️ Stage 6: Common Beginner Pitfalls & Troubleshooting

| Symptom | Cause | Solution |
| :--- | :--- | :--- |
| **`Transition failed`** | Attempting an invalid state jump (e.g. `unconfigured` $\to$ `active`) | Follow the strict order: `unconfigured` $\to$ `configure` $\to$ `activate` |
| **Node is not publishing while active** | Lifecycle publisher was not initialized or activated | In C++, invoke `pub_->on_activate()`; in Python, ensure `super().on_activate(state)` is returned. |
| **`Service unavailable` error** | Target node name does not match service namespace | Verify registered services with `ros2 service list \| grep change_state`. |

---

## 💡 Practice Questions

Before checking the solutions, attempt these practice exercises independently:

### Question 1: Automated Lifecycle Watchdog Manager
Design a node (Python or C++) called `AutomatedLifecycleWatchdog` that:
1. Connects to `lifecycle_msgs/srv/ChangeState` and `lifecycle_msgs/srv/GetState` for `/lifecycle_sensor_node`.
2. Inspects current state before each transition to ensure deterministic validity.
3. Automatically triggers:
   - `TRANSITION_CONFIGURE` (`unconfigured` $\to$ `inactive`)
   - `TRANSITION_ACTIVATE` (`inactive` $\to$ `active`)
   - Supervised runtime execution for a specified duration (e.g., 3 seconds)
   - `TRANSITION_DEACTIVATE` (`active` $\to$ `inactive`)
   - `TRANSITION_CLEANUP` (`inactive` $\to$ `unconfigured`)

### Question 2: Handling Hardware Failure during Configuration
What happens if a sensor driver fails to connect inside `on_configure()`?
1. What value should `on_configure` return to signal failure?
2. Which state does the lifecycle state machine transition into upon failure?

> 💡 **Solutions & Run Commands:** See [solutions/README.md](solutions/README.md) for complete Python & C++ `AutomatedLifecycleWatchdog` code, build steps, run commands, and Question 2 answers.

---

## 🔄 Stage 7: Curriculum Flow: Transition to Lesson 10

```mermaid
flowchart LR
    L9["Lesson 09: Lifecycle Nodes\n(Deterministic State Machines)"] -->|Comprehensive Capstone System| L10["Lesson 10: Capstone Project\n(Virtual Delivery Robot SimpleBot)"]
```

> **The Grand Finale!** You have now mastered:
>
> - Nodes & Topics (Lessons 01 & 02)
> - Services & Actions (Lessons 03 & 04)
> - Dynamic Parameters & Launch Systems (Lessons 05 & 06)
> - TF2 Coordinate Transforms & Custom Interfaces (Lessons 07 & 08)
> - Managed Lifecycle Determinism (Lesson 09)
>
> In **Lesson 10**, you will combine every one of these technologies into the **Virtual Delivery Robot Capstone System**!

- ⬅️ **Previous Lesson:** [Lesson 08: Custom ROS 2 Interfaces](../ros2_learning_interfaces/README.md)
- ➡️ **Next Lesson:** [Lesson 10: Capstone Delivery Robot](../ros2_learning_capstone/README.md)
