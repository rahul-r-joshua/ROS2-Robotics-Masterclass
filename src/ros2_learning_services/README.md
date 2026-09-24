# Lesson 03: ROS 2 Services & State Machine (Python & C++)

**Author:** Rahul Ramasamy  
- **GitHub:** [https://github.com/rahul-r-joshua](https://github.com/rahul-r-joshua)  
- **Portfolio:** [https://rahul-r-joshua.github.io/portfolio/](https://rahul-r-joshua.github.io/portfolio/)  
- **LinkedIn:** [https://www.linkedin.com/in/rahul-ramasamy-in/](https://www.linkedin.com/in/rahul-ramasamy-in/)  
- **Email:** rahul.r.joshua123@gmail.com  

<div align="center">
  <img src="../../assets/gifs/lesson03_services_state_machine_hd.gif" alt="Lesson 03 Services and State Machine Demonstration" width="100%"/>
</div>

---

## 🎯 Learning Objectives

By the end of this lesson, you will be able to:
1. Distinguish between asynchronous continuous Topics and synchronous Request-Response Services.
2. Structure a unified ROS 2 package (`ros2_learning_services`) supporting both **Python (`rclpy`)** and **C++ (`rclcpp`)** implementations.
3. Follow the hands-on developer workflow: create all source files before configuring package metadata.
4. Implement standard service servers using `example_interfaces/srv/SetBool`, `AddTwoInts`, and `Trigger`.
5. Implement non-blocking service clients using asynchronous request submission and waiting routines (`spin_until_future_complete`).
6. Implement a defensive state machine enforcing valid robot transitions:
   $$\text{IDLE} \xrightarrow{\text{START}} \text{RUNNING} \xrightarrow{\text{PAUSE}} \text{PAUSED} \xrightarrow{\text{RESUME}} \text{RUNNING} \xrightarrow{\text{STOP}} \text{STOPPED} \xrightarrow{\text{RESET}} \text{IDLE}$$
7. Explain why `START` is required before `PAUSE` (the robot initializes in `IDLE`, and `PAUSE` is only valid when the robot is actively `RUNNING`).
8. Verify seamless cross-language interoperability between Python and C++ service servers and clients.
9. Inspect, query, and trigger services interactively using the ROS 2 CLI (`ros2 service list`, `ros2 service type`, `ros2 service call`).

---

## 🧠 Concepts

- **Service:** A two-way Request-Response communication mechanism between one server and one or more clients. Best suited for discrete computations, configuration updates, and trigger events.
- **Service Server (`create_service`):** A node that advertises a named service endpoint, processes incoming requests, and returns responses.
- **Service Client (`create_client`):** A node that connects to a service endpoint, submits request messages, and awaits responses.
- **Synchronous vs Asynchronous:** Blocking `call()` halts the calling thread until a response returns, risking node lockup. Non-blocking `call_async()` returns a future/shared future and allows spinning without blocking.
- **State Machine:** A behavioral pattern where transitions between discrete states (`IDLE`, `RUNNING`, `PAUSED`, `STOPPED`) are guarded by strict transition validation logic.

---

## 🏗️ Architecture Diagrams

### 1. Service Request-Response Flow
```mermaid
sequenceDiagram
    autonumber
    actor Client as Service Client (Python / C++)
    participant Server as Service Server (/robot/set_run_mode)
    
    Client->>Server: Request {data: true}
    Note over Server: Validate Transition:<br/>IDLE -> RUNNING
    Server-->>Client: Response {success: true, message: "Mode updated to RUNNING"}
```

### 2. Robot Mode State Machine
```mermaid
stateDiagram-v2
    [*] --> IDLE : System Startup
    IDLE --> RUNNING : START (SetBool true)
    RUNNING --> PAUSED : PAUSE (Trigger)
    PAUSED --> RUNNING : RESUME (Trigger)
    RUNNING --> STOPPED : STOP (SetBool false)
    PAUSED --> STOPPED : STOP (SetBool false)
    STOPPED --> IDLE : RESET (Trigger)
    
    note right of IDLE
        START must be issued first.
        PAUSE from IDLE is rejected!
    end note
    note right of STOPPED
        Direct START or RESUME from
        STOPPED is rejected for safety.
        Must RESET to IDLE first.
    end note
```

---

## 📁 Stage 1: Prerequisite Verification

Verify your ROS 2 Humble environment and required interface packages:

```bash
source /opt/ros/humble/setup.bash
ros2 pkg prefix example_interfaces
```

---

## 📁 Stage 2: Package Creation & Directory Setup

Create the unified package inside your workspace `src` directory:

```bash
mkdir -p ~/ros2_basics_ws/src
cd ~/ros2_basics_ws/src
ros2 pkg create --build-type ament_cmake ros2_learning_services --dependencies rclcpp rclpy example_interfaces
```

Create required subdirectories:

```bash
cd ~/ros2_basics_ws/src/ros2_learning_services
mkdir -p src
mkdir -p ros2_learning_services
mkdir -p solutions
touch ros2_learning_services/__init__.py
```

### Target File Inventory
```
ros2_learning_services/
├── CMakeLists.txt
├── package.xml
├── README.md
├── include/
│   └── ros2_learning_services/
│       ├── calculator_server.hpp
│       ├── calculator_client.hpp
│       ├── set_bool_server.hpp
│       ├── robot_mode_service.hpp
│       ├── robot_mode_client.hpp
│       └── safe_mode_client.hpp
├── ros2_learning_services/
│   ├── __init__.py
│   ├── calculator_server.py
│   ├── calculator_client.py
│   ├── set_bool_server.py
│   ├── robot_mode_service.py
│   └── robot_mode_client.py
├── src/
│   ├── calculator_server.cpp
│   ├── calculator_client.cpp
│   ├── set_bool_server.cpp
│   ├── robot_mode_service.cpp
│   └── robot_mode_client.cpp
└── solutions/
    ├── README.md
    ├── safe_mode_client.py
    └── safe_mode_client.cpp

```

---

## 💻 Stage 3: Source Code Implementation

Follow the beginner step-by-step workflow: create the file with `touch`, open with `gedit`, write the complete code, save, and close.

---

### Step 3.1: Python Calculator Server (`ros2_learning_services/calculator_server.py`)

Create the file:
```bash
touch ~/ros2_basics_ws/src/ros2_learning_services/ros2_learning_services/calculator_server.py
chmod +x ~/ros2_basics_ws/src/ros2_learning_services/ros2_learning_services/calculator_server.py
gedit ~/ros2_basics_ws/src/ros2_learning_services/ros2_learning_services/calculator_server.py &
```

Paste the complete code:
```python
#!/usr/bin/env python3
"""
Lesson 03: Calculator Service Server (Python)
Author: Rahul Ramasamy
"""

import rclpy
from rclpy.executors import ExternalShutdownException
from rclpy.node import Node
from example_interfaces.srv import AddTwoInts


class CalculatorServer(Node):
    def __init__(self):
        super().__init__('calculator_server')
        self.srv = self.create_service(
            AddTwoInts,
            'add_two_ints',
            self.add_two_ints_callback
        )
        self.get_logger().info('Calculator Server online (Python). Ready to add two integers.')

    def add_two_ints_callback(self, request, response):
        response.sum = request.a + request.b
        self.get_logger().info(f'Incoming request: a={request.a}, b={request.b} -> Sum={response.sum}')
        return response


def main(args=None):
    rclpy.init(args=args)
    node = CalculatorServer()
    try:
        rclpy.spin(node)
    except (KeyboardInterrupt, ExternalShutdownException):
        pass
    finally:
        node.destroy_node()
        if rclpy.ok():
            rclpy.shutdown()


if __name__ == '__main__':
    main()
```

---

### Step 3.2: C++ Calculator Server (`src/calculator_server.cpp`)

Create the file:
```bash
touch ~/ros2_basics_ws/src/ros2_learning_services/src/calculator_server.cpp
gedit ~/ros2_basics_ws/src/ros2_learning_services/src/calculator_server.cpp &
```

Paste the complete code:
```cpp
/**
 * @file calculator_server.cpp
 * @brief Lesson 03: Calculator Service Server in C++
 * @author Rahul Ramasamy
 */

#include <memory>
#include "rclcpp/rclcpp.hpp"
#include "example_interfaces/srv/add_two_ints.hpp"

class CalculatorServer : public rclcpp::Node
{
public:
  CalculatorServer()
  : Node("calculator_server")
  {
    service_ = this->create_service<example_interfaces::srv::AddTwoInts>(
      "add_two_ints",
      std::bind(&CalculatorServer::handle_add_two_ints, this,
        std::placeholders::_1, std::placeholders::_2));

    RCLCPP_INFO(this->get_logger(), "Calculator Server online (C++). Ready to add two integers.");
  }

private:
  void handle_add_two_ints(
    const std::shared_ptr<example_interfaces::srv::AddTwoInts::Request> request,
    std::shared_ptr<example_interfaces::srv::AddTwoInts::Response> response)
  {
    response->sum = request->a + request->b;
    RCLCPP_INFO(this->get_logger(), "Incoming request: a=%ld, b=%ld -> Sum=%ld",
      request->a, request->b, response->sum);
  }

  rclcpp::Service<example_interfaces::srv::AddTwoInts>::SharedPtr service_;
};

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<CalculatorServer>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
```

---

### Step 3.3: Python Calculator Client (`ros2_learning_services/calculator_client.py`)

Create the file:
```bash
touch ~/ros2_basics_ws/src/ros2_learning_services/ros2_learning_services/calculator_client.py
chmod +x ~/ros2_basics_ws/src/ros2_learning_services/ros2_learning_services/calculator_client.py
gedit ~/ros2_basics_ws/src/ros2_learning_services/ros2_learning_services/calculator_client.py &
```

Paste the complete code:
```python
#!/usr/bin/env python3
"""
Lesson 03: Calculator Service Client (Python)
Author: Rahul Ramasamy
"""

import sys
import rclpy
from rclpy.executors import ExternalShutdownException
from rclpy.node import Node
from example_interfaces.srv import AddTwoInts


class CalculatorClient(Node):
    def __init__(self):
        super().__init__('calculator_client')
        self.cli = self.create_client(AddTwoInts, 'add_two_ints')
        while not self.cli.wait_for_service(timeout_sec=1.0):
            self.get_logger().info('Service not available, waiting again...')
        self.req = AddTwoInts.Request()

    def send_request(self, a, b):
        self.req.a = a
        self.req.b = b
        return self.cli.call_async(self.req)


def main(args=None):
    rclpy.init(args=args)
    client = CalculatorClient()

    a = int(sys.argv[1]) if len(sys.argv) > 1 else 10
    b = int(sys.argv[2]) if len(sys.argv) > 2 else 20

    future = client.send_request(a, b)
    rclpy.spin_until_future_complete(client, future)

    response = future.result()
    client.get_logger().info(f'Result: {a} + {b} = {response.sum}')

    client.destroy_node()
    if rclpy.ok():
        rclpy.shutdown()


if __name__ == '__main__':
    main()
```

---

### Step 3.4: C++ Calculator Client (`src/calculator_client.cpp`)

Create the file:
```bash
touch ~/ros2_basics_ws/src/ros2_learning_services/src/calculator_client.cpp
gedit ~/ros2_basics_ws/src/ros2_learning_services/src/calculator_client.cpp &
```

Paste the complete code:
```cpp
/**
 * @file calculator_client.cpp
 * @brief Lesson 03: Calculator Service Client in C++
 * @author Rahul Ramasamy
 */

#include <chrono>
#include <memory>
#include "rclcpp/rclcpp.hpp"
#include "example_interfaces/srv/add_two_ints.hpp"

using namespace std::chrono_literals;

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = rclcpp::Node::make_shared("calculator_client");
  auto client = node->create_client<example_interfaces::srv::AddTwoInts>("add_two_ints");

  while (!client->wait_for_service(1s)) {
    if (!rclcpp::ok()) {
      RCLCPP_ERROR(node->get_logger(), "Interrupted while waiting for the service. Exiting.");
      return 0;
    }
    RCLCPP_INFO(node->get_logger(), "Service not available, waiting again...");
  }

  auto request = std::make_shared<example_interfaces::srv::AddTwoInts::Request>();
  request->a = (argc > 1) ? std::stoll(argv[1]) : 15;
  request->b = (argc > 2) ? std::stoll(argv[2]) : 25;

  auto result = client->async_send_request(request);
  if (rclcpp::spin_until_future_complete(node, result) == rclcpp::FutureReturnCode::SUCCESS) {
    RCLCPP_INFO(node->get_logger(), "Result: %ld + %ld = %ld",
      request->a, request->b, result.get()->sum);
  } else {
    RCLCPP_ERROR(node->get_logger(), "Failed to call service add_two_ints");
  }

  rclcpp::shutdown();
  return 0;
}
```

---

### Step 3.5: Python SetBool Server (`ros2_learning_services/set_bool_server.py`)

Create the file:
```bash
touch ~/ros2_basics_ws/src/ros2_learning_services/ros2_learning_services/set_bool_server.py
chmod +x ~/ros2_basics_ws/src/ros2_learning_services/ros2_learning_services/set_bool_server.py
gedit ~/ros2_basics_ws/src/ros2_learning_services/ros2_learning_services/set_bool_server.py &
```

Paste the complete code:
```python
#!/usr/bin/env python3
"""
Lesson 03: Standard SetBool Service Server
Author: Rahul Ramasamy
"""

import rclpy
from rclpy.executors import ExternalShutdownException
from rclpy.node import Node
from example_interfaces.srv import SetBool


class SetBoolServer(Node):
    def __init__(self):
        super().__init__('set_bool_server')
        self.is_run_mode_enabled = False

        self.srv = self.create_service(
            SetBool,
            '/robot/set_run_mode',
            self._handle_set_run_mode
        )
        self.get_logger().info("SetBoolServer online (Python). Exposing '/robot/set_run_mode'")

    def _handle_set_run_mode(self, request: SetBool.Request, response: SetBool.Response) -> SetBool.Response:
        self.is_run_mode_enabled = request.data
        response.success = True

        if self.is_run_mode_enabled:
            response.message = "Run mode ENABLED (data=True). Motors energized and ready for motion."
            self.get_logger().info("[SERVICE CALL] Received data=True -> Run mode ENABLED.")
        else:
            response.message = "Run mode DISABLED (data=False). Motors placed into safe standby."
            self.get_logger().info("[SERVICE CALL] Received data=False -> Run mode DISABLED.")

        return response


def main(args=None):
    rclpy.init(args=args)
    node = SetBoolServer()
    try:
        rclpy.spin(node)
    except (KeyboardInterrupt, ExternalShutdownException):
        pass
    finally:
        node.destroy_node()
        if rclpy.ok():
            rclpy.shutdown()


if __name__ == '__main__':
    main()
```

---

### Step 3.6: C++ SetBool Server (`src/set_bool_server.cpp`)

Create the file:
```bash
touch ~/ros2_basics_ws/src/ros2_learning_services/src/set_bool_server.cpp
gedit ~/ros2_basics_ws/src/ros2_learning_services/src/set_bool_server.cpp &
```

Paste the complete code:
```cpp
/**
 * @file set_bool_server.cpp
 * @brief Lesson 03: Standard SetBool Service Server in C++
 * @author Rahul Ramasamy
 */

#include <memory>
#include <string>
#include "rclcpp/rclcpp.hpp"
#include "example_interfaces/srv/set_bool.hpp"

class SetBoolServer : public rclcpp::Node
{
public:
  SetBoolServer()
  : Node("set_bool_server"), is_run_mode_enabled_(false)
  {
    service_ = this->create_service<example_interfaces::srv::SetBool>(
      "/robot/set_run_mode",
      std::bind(&SetBoolServer::handle_set_run_mode, this,
        std::placeholders::_1, std::placeholders::_2));

    RCLCPP_INFO(this->get_logger(),
      "SetBoolServer online (C++). Exposing service: '/robot/set_run_mode'");
    RCLCPP_INFO(this->get_logger(),
      "Initial run mode state: %s", is_run_mode_enabled_ ? "true" : "false");
  }

private:
  void handle_set_run_mode(
    const std::shared_ptr<example_interfaces::srv::SetBool::Request> request,
    std::shared_ptr<example_interfaces::srv::SetBool::Response> response)
  {
    is_run_mode_enabled_ = request->data;
    response->success = true;

    if (is_run_mode_enabled_) {
      response->message = "Run mode ENABLED (data=True). Motors energized and ready for motion.";
      RCLCPP_INFO(this->get_logger(), "[SERVICE CALL] Received data=True -> Run mode ENABLED.");
    } else {
      response->message = "Run mode DISABLED (data=False). Motors placed into safe standby.";
      RCLCPP_INFO(this->get_logger(), "[SERVICE CALL] Received data=False -> Run mode DISABLED.");
    }
  }

  bool is_run_mode_enabled_;
  rclcpp::Service<example_interfaces::srv::SetBool>::SharedPtr service_;
};

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<SetBoolServer>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
```

---

### Step 3.7: Python Robot Mode State Machine Service (`ros2_learning_services/robot_mode_service.py`)

Create the file:
```bash
touch ~/ros2_basics_ws/src/ros2_learning_services/ros2_learning_services/robot_mode_service.py
chmod +x ~/ros2_basics_ws/src/ros2_learning_services/ros2_learning_services/robot_mode_service.py
gedit ~/ros2_basics_ws/src/ros2_learning_services/ros2_learning_services/robot_mode_service.py &
```

Paste the complete code:
```python
#!/usr/bin/env python3
"""
Lesson 03: Robot Mode State Machine Service Server (Python)
Author: Rahul Ramasamy
"""

import rclpy
from rclpy.executors import ExternalShutdownException
from rclpy.node import Node
from example_interfaces.srv import SetBool, Trigger


class RobotModeService(Node):
    def __init__(self):
        super().__init__('robot_mode_service')
        self.state = 'IDLE'

        self.srv_set_mode = self.create_service(SetBool, '/robot/set_run_mode', self.handle_set_run_mode)
        self.srv_pause = self.create_service(Trigger, '/robot/pause_mode', self.handle_pause_mode)
        self.srv_resume = self.create_service(Trigger, '/robot/resume_mode', self.handle_resume_mode)
        self.srv_reset = self.create_service(Trigger, '/robot/reset_mode', self.handle_reset_mode)

        self.get_logger().info(f"RobotModeService online (Python). Initial state: '{self.state}'")

    def handle_set_run_mode(self, request, response):
        if request.data:  # START requested
            if self.state == 'IDLE':
                self.state = 'RUNNING'
                response.success = True
                response.message = f"Robot transitioned to '{self.state}' mode."
                self.get_logger().info(f"[TRANSITION] {response.message}")
            else:
                response.success = False
                response.message = f"Cannot START from state '{self.state}'. Must be IDLE."
                self.get_logger().warn(f"[REJECTED] {response.message}")
        else:  # STOP requested
            if self.state in ['RUNNING', 'PAUSED']:
                self.state = 'STOPPED'
                response.success = True
                response.message = f"Robot transitioned to '{self.state}' mode."
                self.get_logger().info(f"[TRANSITION] {response.message}")
            else:
                response.success = False
                response.message = f"Cannot STOP from state '{self.state}'. Must be RUNNING or PAUSED."
                self.get_logger().warn(f"[REJECTED] {response.message}")
        return response

    def handle_pause_mode(self, request, response):
        if self.state == 'RUNNING':
            self.state = 'PAUSED'
            response.success = True
            response.message = f"Robot transitioned to '{self.state}' mode."
            self.get_logger().info(f"[TRANSITION] {response.message}")
        else:
            response.success = False
            response.message = f"Cannot PAUSE from state '{self.state}'. START the robot first (must be RUNNING)."
            self.get_logger().warn(f"[REJECTED] {response.message}")
        return response

    def handle_resume_mode(self, request, response):
        if self.state == 'PAUSED':
            self.state = 'RUNNING'
            response.success = True
            response.message = f"Robot resumed to '{self.state}' mode."
            self.get_logger().info(f"[TRANSITION] {response.message}")
        else:
            response.success = False
            response.message = f"Cannot RESUME from state '{self.state}'. Must be in PAUSED mode."
            self.get_logger().warn(f"[REJECTED] {response.message}")
        return response

    def handle_reset_mode(self, request, response):
        if self.state == 'STOPPED':
            self.state = 'IDLE'
            response.success = True
            response.message = f"Robot successfully reset to '{self.state}' mode."
            self.get_logger().info(f"[TRANSITION] {response.message}")
        elif self.state == 'IDLE':
            response.success = True
            response.message = "Robot is already in IDLE mode."
            self.get_logger().info(f"[NO-OP] {response.message}")
        else:
            response.success = False
            response.message = f"Cannot RESET from state '{self.state}'. Must STOP the robot first."
            self.get_logger().warn(f"[REJECTED] {response.message}")
        return response


def main(args=None):
    rclpy.init(args=args)
    node = RobotModeService()
    try:
        rclpy.spin(node)
    except (KeyboardInterrupt, ExternalShutdownException):
        pass
    finally:
        node.destroy_node()
        if rclpy.ok():
            rclpy.shutdown()


if __name__ == '__main__':
    main()
```

---

### Step 3.8: C++ Robot Mode State Machine Service (`src/robot_mode_service.cpp`)

Create the file:
```bash
touch ~/ros2_basics_ws/src/ros2_learning_services/src/robot_mode_service.cpp
gedit ~/ros2_basics_ws/src/ros2_learning_services/src/robot_mode_service.cpp &
```

Paste the complete code:
```cpp
/**
 * @file robot_mode_service.cpp
 * @brief Lesson 03: Robot Mode State Machine Service Server in C++
 * @author Rahul Ramasamy
 */

#include <memory>
#include <string>
#include "rclcpp/rclcpp.hpp"
#include "example_interfaces/srv/set_bool.hpp"
#include "example_interfaces/srv/trigger.hpp"

class RobotModeService : public rclcpp::Node
{
public:
  RobotModeService()
  : Node("robot_mode_service"), state_("IDLE")
  {
    srv_set_mode_ = this->create_service<example_interfaces::srv::SetBool>(
      "/robot/set_run_mode",
      std::bind(&RobotModeService::handle_set_run_mode, this,
        std::placeholders::_1, std::placeholders::_2));

    srv_pause_ = this->create_service<example_interfaces::srv::Trigger>(
      "/robot/pause_mode",
      std::bind(&RobotModeService::handle_pause_mode, this,
        std::placeholders::_1, std::placeholders::_2));

    srv_resume_ = this->create_service<example_interfaces::srv::Trigger>(
      "/robot/resume_mode",
      std::bind(&RobotModeService::handle_resume_mode, this,
        std::placeholders::_1, std::placeholders::_2));

    srv_reset_ = this->create_service<example_interfaces::srv::Trigger>(
      "/robot/reset_mode",
      std::bind(&RobotModeService::handle_reset_mode, this,
        std::placeholders::_1, std::placeholders::_2));

    RCLCPP_INFO(this->get_logger(), "RobotModeService online (C++). Initial state: '%s'", state_.c_str());
  }

private:
  void handle_set_run_mode(
    const std::shared_ptr<example_interfaces::srv::SetBool::Request> request,
    std::shared_ptr<example_interfaces::srv::SetBool::Response> response)
  {
    if (request->data) {
      if (state_ == "IDLE") {
        state_ = "RUNNING";
        response->success = true;
        response->message = "Robot transitioned to 'RUNNING' mode.";
        RCLCPP_INFO(this->get_logger(), "[TRANSITION] %s", response->message.c_str());
      } else {
        response->success = false;
        response->message = "Cannot START from state '" + state_ + "'. Must be IDLE.";
        RCLCPP_WARN(this->get_logger(), "[REJECTED] %s", response->message.c_str());
      }
    } else {
      if (state_ == "RUNNING" || state_ == "PAUSED") {
        state_ = "STOPPED";
        response->success = true;
        response->message = "Robot transitioned to 'STOPPED' mode.";
        RCLCPP_INFO(this->get_logger(), "[TRANSITION] %s", response->message.c_str());
      } else {
        response->success = false;
        response->message = "Cannot STOP from state '" + state_ + "'. Must be RUNNING or PAUSED.";
        RCLCPP_WARN(this->get_logger(), "[REJECTED] %s", response->message.c_str());
      }
    }
  }

  void handle_pause_mode(
    const std::shared_ptr<example_interfaces::srv::Trigger::Request> /*request*/,
    std::shared_ptr<example_interfaces::srv::Trigger::Response> response)
  {
    if (state_ == "RUNNING") {
      state_ = "PAUSED";
      response->success = true;
      response->message = "Robot transitioned to 'PAUSED' mode.";
      RCLCPP_INFO(this->get_logger(), "[TRANSITION] %s", response->message.c_str());
    } else {
      response->success = false;
      response->message = "Cannot PAUSE from state '" + state_ + "'. START the robot first (must be RUNNING).";
      RCLCPP_WARN(this->get_logger(), "[REJECTED] %s", response->message.c_str());
    }
  }

  void handle_resume_mode(
    const std::shared_ptr<example_interfaces::srv::Trigger::Request> /*request*/,
    std::shared_ptr<example_interfaces::srv::Trigger::Response> response)
  {
    if (state_ == "PAUSED") {
      state_ = "RUNNING";
      response->success = true;
      response->message = "Robot resumed to 'RUNNING' mode.";
      RCLCPP_INFO(this->get_logger(), "[TRANSITION] %s", response->message.c_str());
    } else {
      response->success = false;
      response->message = "Cannot RESUME from state '" + state_ + "'. Must be in PAUSED mode.";
      RCLCPP_WARN(this->get_logger(), "[REJECTED] %s", response->message.c_str());
    }
  }

  void handle_reset_mode(
    const std::shared_ptr<example_interfaces::srv::Trigger::Request> /*request*/,
    std::shared_ptr<example_interfaces::srv::Trigger::Response> response)
  {
    if (state_ == "STOPPED") {
      state_ = "IDLE";
      response->success = true;
      response->message = "Robot successfully reset to 'IDLE' mode.";
      RCLCPP_INFO(this->get_logger(), "[TRANSITION] %s", response->message.c_str());
    } else if (state_ == "IDLE") {
      response->success = true;
      response->message = "Robot is already in IDLE mode.";
      RCLCPP_INFO(this->get_logger(), "[NO-OP] %s", response->message.c_str());
    } else {
      response->success = false;
      response->message = "Cannot RESET from state '" + state_ + "'. Must STOP the robot first.";
      RCLCPP_WARN(this->get_logger(), "[REJECTED] %s", response->message.c_str());
    }
  }

  std::string state_;
  rclcpp::Service<example_interfaces::srv::SetBool>::SharedPtr srv_set_mode_;
  rclcpp::Service<example_interfaces::srv::Trigger>::SharedPtr srv_pause_;
  rclcpp::Service<example_interfaces::srv::Trigger>::SharedPtr srv_resume_;
  rclcpp::Service<example_interfaces::srv::Trigger>::SharedPtr srv_reset_;
};

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<RobotModeService>();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
```

---

### Step 3.9: Python Robot Mode Client (`ros2_learning_services/robot_mode_client.py`)

Create the file:
```bash
touch ~/ros2_basics_ws/src/ros2_learning_services/ros2_learning_services/robot_mode_client.py
chmod +x ~/ros2_basics_ws/src/ros2_learning_services/ros2_learning_services/robot_mode_client.py
gedit ~/ros2_basics_ws/src/ros2_learning_services/ros2_learning_services/robot_mode_client.py &
```

Paste the complete code:
```python
#!/usr/bin/env python3
"""
Lesson 03: Robot Mode Client (Python)
Author: Rahul Ramasamy
"""

import sys
import rclpy
from rclpy.executors import ExternalShutdownException
from rclpy.node import Node
from example_interfaces.srv import SetBool, Trigger


class RobotModeClient(Node):
    def __init__(self):
        super().__init__('robot_mode_client')
        self.cli_set_mode = self.create_client(SetBool, '/robot/set_run_mode')
        self.cli_pause = self.create_client(Trigger, '/robot/pause_mode')
        self.cli_resume = self.create_client(Trigger, '/robot/resume_mode')
        self.cli_reset = self.create_client(Trigger, '/robot/reset_mode')

    def send_command(self, cmd: str):
        cmd = cmd.lower()
        if cmd == 'start':
            return self._call(self.cli_set_mode, SetBool.Request(data=True), '/robot/set_run_mode')
        elif cmd == 'stop':
            return self._call(self.cli_set_mode, SetBool.Request(data=False), '/robot/set_run_mode')
        elif cmd == 'pause':
            return self._call(self.cli_pause, Trigger.Request(), '/robot/pause_mode')
        elif cmd == 'resume':
            return self._call(self.cli_resume, Trigger.Request(), '/robot/resume_mode')
        elif cmd == 'reset':
            return self._call(self.cli_reset, Trigger.Request(), '/robot/reset_mode')
        else:
            self.get_logger().error(f"Unknown command: '{cmd}'. Valid: start, stop, pause, resume, reset")
            return None

    def _call(self, client, req, srv_name):
        if not client.wait_for_service(timeout_sec=2.0):
            self.get_logger().error(f"Service {srv_name} not available.")
            return None
        future = client.call_async(req)
        rclpy.spin_until_future_complete(self, future)
        return future.result()


def main(args=None):
    rclpy.init(args=args)
    client = RobotModeClient()
    cmd = sys.argv[1] if len(sys.argv) > 1 else 'start'

    res = client.send_command(cmd)
    if res:
        status = "SUCCESS" if res.success else "FAILED"
        client.get_logger().info(f"[{status}] Server response: {res.message}")

    client.destroy_node()
    if rclpy.ok():
        rclpy.shutdown()


if __name__ == '__main__':
    main()
```

---

### Step 3.10: C++ Robot Mode Client (`src/robot_mode_client.cpp`)

Create the file:
```bash
touch ~/ros2_basics_ws/src/ros2_learning_services/src/robot_mode_client.cpp
gedit ~/ros2_basics_ws/src/ros2_learning_services/src/robot_mode_client.cpp &
```

Paste the complete code:
```cpp
/**
 * @file robot_mode_client.cpp
 * @brief Lesson 03: Robot Mode Client in C++
 * @author Rahul Ramasamy
 */

#include <chrono>
#include <memory>
#include <string>
#include "rclcpp/rclcpp.hpp"
#include "example_interfaces/srv/set_bool.hpp"
#include "example_interfaces/srv/trigger.hpp"

using namespace std::chrono_literals;

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = rclcpp::Node::make_shared("robot_mode_client");
  std::string cmd = (argc > 1) ? argv[1] : "start";

  if (cmd == "start" || cmd == "stop") {
    auto client = node->create_client<example_interfaces::srv::SetBool>("/robot/set_run_mode");
    if (!client->wait_for_service(2s)) {
      RCLCPP_ERROR(node->get_logger(), "Service /robot/set_run_mode not available.");
      rclcpp::shutdown();
      return 1;
    }
    auto request = std::make_shared<example_interfaces::srv::SetBool::Request>();
    request->data = (cmd == "start");
    auto future = client->async_send_request(request);
    if (rclcpp::spin_until_future_complete(node, future) == rclcpp::FutureReturnCode::SUCCESS) {
      auto res = future.get();
      RCLCPP_INFO(node->get_logger(), "[%s] Server response: %s",
        res->success ? "SUCCESS" : "FAILED", res->message.c_str());
    }
  } else if (cmd == "pause" || cmd == "resume" || cmd == "reset") {
    std::string srv_name = (cmd == "pause") ? "/robot/pause_mode" :
                           (cmd == "resume") ? "/robot/resume_mode" : "/robot/reset_mode";
    auto client = node->create_client<example_interfaces::srv::Trigger>(srv_name);
    if (!client->wait_for_service(2s)) {
      RCLCPP_ERROR(node->get_logger(), "Service %s not available.", srv_name.c_str());
      rclcpp::shutdown();
      return 1;
    }
    auto request = std::make_shared<example_interfaces::srv::Trigger::Request>();
    auto future = client->async_send_request(request);
    if (rclcpp::spin_until_future_complete(node, future) == rclcpp::FutureReturnCode::SUCCESS) {
      auto res = future.get();
      RCLCPP_INFO(node->get_logger(), "[%s] Server response: %s",
        res->success ? "SUCCESS" : "FAILED", res->message.c_str());
    }
  } else {
    RCLCPP_ERROR(node->get_logger(), "Unknown command: '%s'. Valid: start, stop, pause, resume, reset", cmd.c_str());
  }

  rclcpp::shutdown();
  return 0;
}
```

---

## ⚙️ Stage 4: Package Metadata & Build Configuration

### Step 4.1: `package.xml`
Create/edit `package.xml`:
```bash
gedit ~/ros2_basics_ws/src/ros2_learning_services/package.xml &
```

Paste the complete content:
```xml
<?xml version="1.0"?>
<?xml-model href="http://download.ros.org/schema/package_format3.xsd" schematypens="http://www.w3.org/2001/XMLSchema"?>
<package format="3">
  <name>ros2_learning_services</name>
  <version>1.0.0</version>
  <description>Lesson 03: ROS 2 Services, Clients, and State Machine fundamentals (Python &amp; C++)</description>
  <maintainer email="rahul.r.joshua123@gmail.com">Rahul Ramasamy</maintainer>
  <license>MIT</license>
  <author email="rahul.r.joshua123@gmail.com">Rahul Ramasamy</author>

  <buildtool_depend>ament_cmake</buildtool_depend>
  <buildtool_depend>ament_cmake_python</buildtool_depend>

  <depend>rclcpp</depend>
  <depend>rclpy</depend>
  <depend>example_interfaces</depend>

  <export>
    <build_type>ament_cmake</build_type>
  </export>
</package>
```

---

### Step 4.2: `CMakeLists.txt`
Create/edit `CMakeLists.txt`:
```bash
gedit ~/ros2_basics_ws/src/ros2_learning_services/CMakeLists.txt &
```

Paste the complete content:
```cmake
cmake_minimum_required(VERSION 3.8)
project(ros2_learning_services)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(ament_cmake_python REQUIRED)
find_package(rclcpp REQUIRED)
find_package(rclpy REQUIRED)
find_package(example_interfaces REQUIRED)

include_directories(include)

# Install Python package module
ament_python_install_package(${PROJECT_NAME})

# Install Python executables
install(PROGRAMS
  ${PROJECT_NAME}/calculator_server.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME calculator_server
)
install(PROGRAMS
  ${PROJECT_NAME}/calculator_server.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME calculator_server_py
)

install(PROGRAMS
  ${PROJECT_NAME}/calculator_client.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME calculator_client
)
install(PROGRAMS
  ${PROJECT_NAME}/calculator_client.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME calculator_client_py
)

install(PROGRAMS
  ${PROJECT_NAME}/robot_mode_service.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME robot_mode_service
)
install(PROGRAMS
  ${PROJECT_NAME}/robot_mode_service.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME robot_mode_service_py
)

install(PROGRAMS
  ${PROJECT_NAME}/robot_mode_client.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME robot_mode_client
)
install(PROGRAMS
  ${PROJECT_NAME}/robot_mode_client.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME robot_mode_client_py
)

install(PROGRAMS
  ${PROJECT_NAME}/set_bool_server.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME set_bool_server
)
install(PROGRAMS
  ${PROJECT_NAME}/set_bool_server.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME set_bool_server_py
)

# C++ Executables
add_executable(calculator_server_cpp src/calculator_server.cpp)
ament_target_dependencies(calculator_server_cpp rclcpp example_interfaces)

add_executable(calculator_client_cpp src/calculator_client.cpp)
ament_target_dependencies(calculator_client_cpp rclcpp example_interfaces)

add_executable(robot_mode_service_cpp src/robot_mode_service.cpp)
ament_target_dependencies(robot_mode_service_cpp rclcpp example_interfaces)

add_executable(robot_mode_client_cpp src/robot_mode_client.cpp)
ament_target_dependencies(robot_mode_client_cpp rclcpp example_interfaces)

add_executable(set_bool_server_cpp src/set_bool_server.cpp)
ament_target_dependencies(set_bool_server_cpp rclcpp example_interfaces)

# Install C++ executables
install(TARGETS
  calculator_server_cpp
  calculator_client_cpp
  robot_mode_service_cpp
  robot_mode_client_cpp
  set_bool_server_cpp
  DESTINATION lib/${PROJECT_NAME}
)

install(DIRECTORY include/
  DESTINATION include
)

# Optional / Challenge Solutions (built automatically if solutions/ files are present)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/solutions/safe_mode_client.py")
  install(PROGRAMS
    solutions/safe_mode_client.py
    DESTINATION lib/${PROJECT_NAME}
    RENAME safe_mode_client
  )
  install(PROGRAMS
    solutions/safe_mode_client.py
    DESTINATION lib/${PROJECT_NAME}
    RENAME safe_mode_client_py
  )
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/solutions/safe_mode_client.cpp")
  add_executable(safe_mode_client_cpp solutions/safe_mode_client.cpp)
  ament_target_dependencies(safe_mode_client_cpp rclcpp example_interfaces)
  install(TARGETS safe_mode_client_cpp DESTINATION lib/${PROJECT_NAME})
endif()

ament_package()
```

---

## 🔨 Stage 5: Building the Workspace

Build the unified package:

```bash
cd ~/ros2_basics_ws
source /opt/ros/humble/setup.bash
colcon build --symlink-install --packages-select ros2_learning_services
source install/setup.bash
```

Verify all executables are registered:
```bash
ros2 pkg executables ros2_learning_services
```

Expected output includes:
```
ros2_learning_services calculator_client
ros2_learning_services calculator_client_cpp
ros2_learning_services calculator_client_py
ros2_learning_services calculator_server
ros2_learning_services calculator_server_cpp
ros2_learning_services calculator_server_py
ros2_learning_services robot_mode_client
ros2_learning_services robot_mode_client_cpp
ros2_learning_services robot_mode_client_py
ros2_learning_services robot_mode_service
ros2_learning_services robot_mode_service_cpp
ros2_learning_services robot_mode_service_py
ros2_learning_services set_bool_server
ros2_learning_services set_bool_server_cpp
ros2_learning_services set_bool_server_py
```

---

## 🚀 Stage 6: Running & Cross-Language Verification

### Scenario A: Python Server $\leftrightarrow$ Python Client
**Terminal 1:**
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_services calculator_server_py
```

**Terminal 2:**
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_services calculator_client_py 7 14
```

---

### Scenario B: C++ Server $\leftrightarrow$ C++ Client
**Terminal 1:**
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_services calculator_server_cpp
```

**Terminal 2:**
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_services calculator_client_cpp 100 250
```

---

### Scenario C: Cross-Language Interoperability
ROS 2 uses DDS message serialization over the network. Language boundaries are completely transparent:

> [!TIP] State Machine Persistence Between Tests
> The `RobotModeService` maintains internal state across calls. If a test sequence leaves the server in the `STOPPED` state, running a new sequence starting with `start` will be rejected (`Cannot START from state 'STOPPED'. Must be IDLE.`). Always issue the `reset` command at the end of a test, or restart the server node before starting a new test run.

#### Test 1: Python Client calling C++ Server
**Terminal 1 (C++ Server):**
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_services robot_mode_service_cpp
```

**Terminal 2 (Python Client):**
Run each transition command sequentially:

```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_services robot_mode_client_py start
```

```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_services robot_mode_client_py pause
```

```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_services robot_mode_client_py resume
```

```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_services robot_mode_client_py stop
```

```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_services robot_mode_client_py reset
```

#### Test 2: C++ Client calling Python Server
**Terminal 1 (Python Server):**
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_services robot_mode_service_py
```

**Terminal 2 (C++ Client):**
Run each transition command sequentially:

```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_services robot_mode_client_cpp start
```

```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_services robot_mode_client_cpp pause
```

```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_services robot_mode_client_cpp resume
```

```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_services robot_mode_client_cpp stop
```

```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_services robot_mode_client_cpp reset
```

---

### Scenario D: Inspecting Services via CLI
With the server running in Terminal 1, run each inspection command in a new terminal:

#### 1. List Active Services
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 service list
```

#### 2. Query Service Type
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 service type /robot/set_run_mode
```

#### 3. Find Services by Type
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 service find example_interfaces/srv/SetBool
```

#### 4. Inspect Service Interface Definition
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 interface show example_interfaces/srv/SetBool
```

#### 5. Option A: Call Run Mode Service via CLI
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 service call /robot/set_run_mode example_interfaces/srv/SetBool "{data: true}"
```

#### 5. Option B: Call Mode Alias Service via CLI
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 service call /robot/set_mode example_interfaces/srv/SetBool "{data: true}"
```

> [!IMPORTANT] Keep Terminal 1 Actively Running
> ROS 2 services are direct point-to-point server-client interactions. You must keep **Terminal 1** (`robot_mode_service` or `set_bool_server`) actively running before executing `ros2 service call` in Terminal 2 or 3. If Terminal 1 is not running, the command will block with `waiting for service to become available...`. Both `/robot/set_run_mode` and `/robot/set_mode` are supported as valid service endpoints in Lesson 03.

#### 6. Trigger Pause Service via CLI
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 service call /robot/pause_mode example_interfaces/srv/Trigger "{}"
```

---

## ❓ Stage 7: Questions & Challenge Exercises

### Conceptual Review Questions
1. **Why must `START` be sent before `PAUSE`?**
   - *Answer:* The state machine initializes in `IDLE`. A robot cannot pause an action it hasn't begun. The state machine guards require the robot to be in `RUNNING` state before accepting a `PAUSE` command.
2. **Why is calling a service synchronously (`call()`) dangerous inside a single-threaded node?**
   - *Answer:* If the server is unresponsive or takes time to process, `call()` blocks the execution thread. Because the single-threaded executor cannot process incoming callbacks while blocked, this can cause deadlocks if the service relies on incoming messages or timers.
3. **What is the structural difference between a Topic message and a Service definition?**
   - *Answer:* A topic definition (`.msg`) contains only data fields. A service definition (`.srv`) is divided into two sections separated by `---`: request fields above the separator and response fields below it.

### Challenge: Automated Safe Mode Sequence Client
Implement an automated sequence client that verifies the complete robot state machine:
1. Probes DDS for all 4 robot services (`/robot/set_run_mode`, `/robot/pause_mode`, `/robot/resume_mode`, `/robot/reset_mode`).
2. Issues `RESET` $\to$ `START` $\to$ `PAUSE` $\to$ `RESUME` $\to$ `STOP`.
3. Intentionally submits an invalid command (e.g., `START` directly from `STOPPED`) and confirms that the server defensively rejects it (`success=False`).

---

## 💡 Stage 8: Challenge Solution Reference

The challenge solution is provided in both **Python** (`solutions/safe_mode_client.py`) and **C++** (`solutions/safe_mode_client.cpp`).

Run the solution against either Python or C++ server:

#### Terminal 1 — Option A: Start Robot Mode Service (Python Server)
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_services robot_mode_service
```

#### Terminal 1 — Option B: Start Robot Mode Service (C++ Server)
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_services robot_mode_service_cpp
```

#### Terminal 2 — Option A: Run Safe Mode Client Solution (Python)
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_services safe_mode_client_py
```

#### Terminal 2 — Option B: Run Safe Mode Client Solution (C++)
```bash
source /opt/ros/humble/setup.bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_services safe_mode_client_cpp
```

For complete step-by-step instructions, see [solutions/README.md](solutions/README.md).

---

## 🛠️ Stage 9: Troubleshooting Guide

| Issue | Cause | Resolution |
|---|---|---|
| `Service /robot/set_run_mode not available, waiting again...` | Server node is not running or running on a different domain. | Check `ros2 service list`. Ensure both terminals use the same `ROS_DOMAIN_ID`. |
| `waiting for service to become available...` (calling `/robot/set_mode`) | Service name typo. In Lesson 03, the service is `/robot/set_run_mode`. | Run `ros2 service call /robot/set_run_mode example_interfaces/srv/SetBool "{data: true}"`. |
| `[REJECTED] Cannot PAUSE from state 'IDLE'` | State machine rule violation. | You must call `START` (`SetBool {data: true}`) to enter `RUNNING` before `PAUSE` is valid. |
| `[REJECTED] Cannot START from state 'STOPPED'` | Server state is persistent from a prior test run. | Issue a `reset` command (`robot_mode_client_py reset`) to return to `IDLE`, or restart the server node. |
| `ModuleNotFoundError: No module named 'ros2_learning_services'` | Package module not installed or environment not sourced. | Ensure `ament_python_install_package` is in `CMakeLists.txt` and run `source install/setup.bash`. |
| Client hangs indefinitely | Synchronous blocking call on unavailable service. | Use `wait_for_service(timeout_sec=...)` and asynchronous `call_async()` with timeout logic. |

---

## 🔄 Stage 10: Curriculum Flow: Transition to Lesson 04

```mermaid
flowchart LR
    L3["Lesson 03: Services\n(Short Synchronous Requests)"] -->|Long-Running Feedback & Preemption| L4["Lesson 04: Actions\n(Asynchronous Goals & Cancellation)"]
```

> **Why Actions?** Services block the caller until complete, making them unsuitable for operations that take seconds or minutes (like navigating a robot 5 meters).
>
> In **Lesson 04**, you will learn **ROS 2 Actions**—enabling goal tracking, periodic continuous feedback, and mid-flight cancellation!

- ⬅️ **Previous Lesson:** [Lesson 02: Topics & Velocity Control](../ros2_learning_topics/README.md)
- ➡️ **Next Lesson:** [Lesson 04: Actions & Navigation](../ros2_learning_actions/README.md)
