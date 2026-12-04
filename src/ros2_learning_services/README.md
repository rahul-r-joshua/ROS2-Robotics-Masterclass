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
    IDLE --> STOPPED : STOP (SetBool false)
    PAUSED --> RUNNING : START / RESUME
    RUNNING --> PAUSED : PAUSE (Trigger)
    RUNNING --> STOPPED : STOP (SetBool false)
    PAUSED --> STOPPED : STOP (SetBool false)
    PAUSED --> IDLE : RESET (Trigger)
    STOPPED --> IDLE : RESET (Trigger)
    
    note right of IDLE
        PAUSE or RESUME from IDLE is rejected.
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
*What this checks:* Verifies that the standard ROS 2 `example_interfaces` package (which provides `AddTwoInts`, `SetBool`, and `Trigger`) is installed on your system.

*Expected Output:*
```text
/opt/ros/humble
```
*What the output means:* Seeing `/opt/ros/humble` confirms ROS 2 Humble and its built-in service definitions are installed and ready to use.

---

## 📁 Stage 2: Package Creation & Directory Setup

Create the unified package inside your workspace `src` directory:

```bash
mkdir -p ~/ros2_basics_ws/src
cd ~/ros2_basics_ws/src
ros2 pkg create --build-type ament_cmake ros2_learning_services --dependencies rclcpp rclpy example_interfaces
```
*What this runs:* Uses ROS 2's package generator to scaffold a new `ros2_learning_services` folder with a starter `CMakeLists.txt` and `package.xml` pre-wired to `rclcpp`, `rclpy`, and `example_interfaces`.

*Expected Output:*
```text
going to create a new package
package name: ros2_learning_services
destination directory: /home/<user>/ros2_basics_ws/src
package format: 3
...
creating folder ./ros2_learning_services
creating ./ros2_learning_services/package.xml
creating source and include folder
creating folder ./ros2_learning_services/src
creating folder ./ros2_learning_services/include/ros2_learning_services
creating ./ros2_learning_services/CMakeLists.txt
```
*What the output means:* ROS 2 created the empty package skeleton and listed every file and folder it generated for you (you can safely ignore the reminder warning about picking a license like `MIT`).

Create required subdirectories:

```bash
cd ~/ros2_basics_ws/src/ros2_learning_services
mkdir -p include/ros2_learning_services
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
Lesson 03: Calculator Service Server
Implements example_interfaces/srv/AddTwoInts to teach synchronous/asynchronous RPC.

Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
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
            self._add_two_ints_callback
        )
        self.get_logger().info("Calculator Service Server ready on service 'add_two_ints'.")

    def _add_two_ints_callback(self, request, response):
        response.sum = request.a + request.b
        self.get_logger().info(f"Received Request: a={request.a}, b={request.b} -> Returning sum={response.sum}")
        return response


def main(args=None):
    rclpy.init(args=args)
    node = CalculatorServer()
    try:
        rclpy.spin(node)
    except (KeyboardInterrupt, ExternalShutdownException):
        node.get_logger().info("Calculator Server shutting down...")
    finally:
        node.destroy_node()
        if rclpy.ok():
            rclpy.shutdown()


if __name__ == '__main__':
    main()
```

---

### Step 3.2: C++ Calculator Server (`include/ros2_learning_services/calculator_server.hpp` & `src/calculator_server.cpp`)

#### Header File (`include/ros2_learning_services/calculator_server.hpp`)

Create the header file:
```bash
mkdir -p ~/ros2_basics_ws/src/ros2_learning_services/include/ros2_learning_services
touch ~/ros2_basics_ws/src/ros2_learning_services/include/ros2_learning_services/calculator_server.hpp
gedit ~/ros2_basics_ws/src/ros2_learning_services/include/ros2_learning_services/calculator_server.hpp &
```

Paste the complete header:
```cpp
/**
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#pragma once

#include <memory>
#include "rclcpp/rclcpp.hpp"
#include "example_interfaces/srv/add_two_ints.hpp"

namespace ros2_learning_services
{

class CalculatorServer : public rclcpp::Node
{
public:
  CalculatorServer();

private:
  void add_callback(
    const std::shared_ptr<example_interfaces::srv::AddTwoInts::Request> request,
    std::shared_ptr<example_interfaces::srv::AddTwoInts::Response> response);

  rclcpp::Service<example_interfaces::srv::AddTwoInts>::SharedPtr service_;
};

}  // namespace ros2_learning_services
```

#### Implementation File (`src/calculator_server.cpp`)

Create the source file:
```bash
mkdir -p ~/ros2_basics_ws/src/ros2_learning_services/src
touch ~/ros2_basics_ws/src/ros2_learning_services/src/calculator_server.cpp
gedit ~/ros2_basics_ws/src/ros2_learning_services/src/calculator_server.cpp &
```

Paste the complete code:
```cpp
/**
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#include "ros2_learning_services/calculator_server.hpp"

namespace ros2_learning_services
{

CalculatorServer::CalculatorServer()
: Node("calculator_server_cpp")
{
  service_ = this->create_service<example_interfaces::srv::AddTwoInts>(
    "add_two_ints",
    std::bind(&CalculatorServer::add_callback, this, std::placeholders::_1, std::placeholders::_2));
  RCLCPP_INFO(this->get_logger(), "Calculator Service Server (C++) ready on 'add_two_ints'.");
}

void CalculatorServer::add_callback(
  const std::shared_ptr<example_interfaces::srv::AddTwoInts::Request> request,
  std::shared_ptr<example_interfaces::srv::AddTwoInts::Response> response)
{
  response->sum = request->a + request->b;
  RCLCPP_INFO(
    this->get_logger(),
    "Received Request (C++): a=%ld, b=%ld -> Returning sum=%ld",
    request->a, request->b, response->sum);
}

}  // namespace ros2_learning_services

int main(int argc, char * argv[])
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<ros2_learning_services::CalculatorServer>();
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
Lesson 03: Calculator Service Client
Sends an asynchronous request to 'add_two_ints' and handles the response future.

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
from example_interfaces.srv import AddTwoInts


class CalculatorClient(Node):
    def __init__(self):
        super().__init__('calculator_client')
        self.client = self.create_client(AddTwoInts, 'add_two_ints')

    def send_request(self, a: int, b: int):
        while rclpy.ok() and not self.client.wait_for_service(timeout_sec=1.0):
            self.get_logger().info("Service 'add_two_ints' not available, waiting...")

        if not rclpy.ok():
            return None

        request = AddTwoInts.Request()
        request.a = a
        request.b = b

        self.get_logger().info(f"Sending request: {a} + {b}...")
        future = self.client.call_async(request)
        return future


def main(args=None):
    rclpy.init(args=args)
    client_node = CalculatorClient()

    try:
        cli_args = remove_ros_args(sys.argv)
        try:
            a = int(cli_args[1]) if len(cli_args) > 1 else 15
            b = int(cli_args[2]) if len(cli_args) > 2 else 27
        except ValueError:
            client_node.get_logger().error("Arguments must be integers: calculator_client <a> <b>")
            return

        future = client_node.send_request(a, b)
        if future is None:
            return
        rclpy.spin_until_future_complete(client_node, future)

        if future.result() is not None:
            client_node.get_logger().info(f"Response Received: {a} + {b} = {future.result().sum}")
        else:
            client_node.get_logger().error(f"Service call failed: {future.exception()}")
    except (KeyboardInterrupt, ExternalShutdownException):
        pass
    finally:
        try:
            client_node.destroy_node()
        except Exception:
            pass
        if rclpy.ok():
            rclpy.shutdown()


if __name__ == '__main__':
    main()
```

---

### Step 3.4: C++ Calculator Client (`include/ros2_learning_services/calculator_client.hpp` & `src/calculator_client.cpp`)

#### Header File (`include/ros2_learning_services/calculator_client.hpp`)

Create the header file:
```bash
mkdir -p ~/ros2_basics_ws/src/ros2_learning_services/include/ros2_learning_services
touch ~/ros2_basics_ws/src/ros2_learning_services/include/ros2_learning_services/calculator_client.hpp
gedit ~/ros2_basics_ws/src/ros2_learning_services/include/ros2_learning_services/calculator_client.hpp &
```

Paste the complete header:
```cpp
/**
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#pragma once

#include <memory>
#include "rclcpp/rclcpp.hpp"
#include "example_interfaces/srv/add_two_ints.hpp"

namespace ros2_learning_services
{

class CalculatorClient : public rclcpp::Node
{
public:
  CalculatorClient();
  bool call_service(int64_t a, int64_t b, int64_t & result);

private:
  rclcpp::Client<example_interfaces::srv::AddTwoInts>::SharedPtr client_;
};

}  // namespace ros2_learning_services
```

#### Implementation File (`src/calculator_client.cpp`)

Create the source file:
```bash
mkdir -p ~/ros2_basics_ws/src/ros2_learning_services/src
touch ~/ros2_basics_ws/src/ros2_learning_services/src/calculator_client.cpp
gedit ~/ros2_basics_ws/src/ros2_learning_services/src/calculator_client.cpp &
```

Paste the complete code:
```cpp
/**
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#include <chrono>
#include <cstdlib>
#include "ros2_learning_services/calculator_client.hpp"

using namespace std::chrono_literals;

namespace ros2_learning_services
{

CalculatorClient::CalculatorClient()
: Node("calculator_client_cpp")
{
  client_ = this->create_client<example_interfaces::srv::AddTwoInts>("add_two_ints");
}

bool CalculatorClient::call_service(int64_t a, int64_t b, int64_t & result)
{
  RCLCPP_INFO(this->get_logger(), "Calculator Client (C++) waiting for 'add_two_ints' service...");
  while (!client_->wait_for_service(1s)) {
    if (!rclcpp::ok()) {
      RCLCPP_ERROR(this->get_logger(), "Interrupted while waiting for service. Exiting.");
      return false;
    }
    RCLCPP_INFO(this->get_logger(), "Service not available, waiting again...");
  }

  auto request = std::make_shared<example_interfaces::srv::AddTwoInts::Request>();
  request->a = a;
  request->b = b;

  RCLCPP_INFO(this->get_logger(), "Sending request (C++): a=%ld, b=%ld", a, b);

  auto result_future = client_->async_send_request(request);
  if (rclcpp::spin_until_future_complete(this->get_node_base_interface(), result_future) ==
    rclcpp::FutureReturnCode::SUCCESS)
  {
    auto response = result_future.get();
    result = response->sum;
    RCLCPP_INFO(this->get_logger(), "Received response (C++): Sum = %ld", result);
    return true;
  }
  RCLCPP_ERROR(this->get_logger(), "Failed to call service add_two_ints");
  return false;
}

}  // namespace ros2_learning_services

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);

  int64_t a = 20;
  int64_t b = 22;
  auto non_ros_args = rclcpp::remove_ros_arguments(argc, argv);
  if (non_ros_args.size() >= 2) {
    a = std::atoll(non_ros_args[1].c_str());
  }
  if (non_ros_args.size() >= 3) {
    b = std::atoll(non_ros_args[2].c_str());
  }

  auto client_node = std::make_shared<ros2_learning_services::CalculatorClient>();
  int64_t sum = 0;
  bool ok = client_node->call_service(a, b, sum);

  rclcpp::shutdown();
  return ok ? 0 : 1;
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
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/

Demonstrates direct request/response communication using the standard
example_interfaces/srv/SetBool interface on service '/robot/set_run_mode'.

Semantic Definition:
- request.data = True  -> Enable run mode (energize drives)
- request.data = False -> Disable run mode (safe standby)
"""

import rclpy
from rclpy.executors import ExternalShutdownException
from rclpy.node import Node
from example_interfaces.srv import SetBool


class SetBoolServer(Node):
    """A minimal service server exposing /robot/set_run_mode using example_interfaces/srv/SetBool."""

    def __init__(self):
        super().__init__('set_bool_server')
        self.is_run_mode_enabled = False

        # Expose primary and alias service names
        self.srv = self.create_service(
            SetBool,
            '/robot/set_run_mode',
            self._handle_set_run_mode
        )
        self.srv_alias = self.create_service(
            SetBool,
            '/robot/set_mode',
            self._handle_set_run_mode
        )
        self.get_logger().info("SetBoolServer online. Exposing services: '/robot/set_run_mode' & '/robot/set_mode' [example_interfaces/srv/SetBool]")
        self.get_logger().info(f"Initial run mode state: {self.is_run_mode_enabled}")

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

### Step 3.6: C++ SetBool Server (`include/ros2_learning_services/set_bool_server.hpp` & `src/set_bool_server.cpp`)

#### Header File (`include/ros2_learning_services/set_bool_server.hpp`)

Create the header file:
```bash
mkdir -p ~/ros2_basics_ws/src/ros2_learning_services/include/ros2_learning_services
touch ~/ros2_basics_ws/src/ros2_learning_services/include/ros2_learning_services/set_bool_server.hpp
gedit ~/ros2_basics_ws/src/ros2_learning_services/include/ros2_learning_services/set_bool_server.hpp &
```

Paste the complete header:
```cpp
/**
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#pragma once

#include <memory>
#include "rclcpp/rclcpp.hpp"
#include "example_interfaces/srv/set_bool.hpp"

namespace ros2_learning_services
{

class SetBoolServer : public rclcpp::Node
{
public:
  SetBoolServer();

private:
  void handle_set_run_mode(
    const std::shared_ptr<example_interfaces::srv::SetBool::Request> request,
    std::shared_ptr<example_interfaces::srv::SetBool::Response> response);

  bool is_run_mode_enabled_;
  rclcpp::Service<example_interfaces::srv::SetBool>::SharedPtr service_;
  rclcpp::Service<example_interfaces::srv::SetBool>::SharedPtr service_alias_;
};

}  // namespace ros2_learning_services
```

#### Implementation File (`src/set_bool_server.cpp`)

Create the source file:
```bash
mkdir -p ~/ros2_basics_ws/src/ros2_learning_services/src
touch ~/ros2_basics_ws/src/ros2_learning_services/src/set_bool_server.cpp
gedit ~/ros2_basics_ws/src/ros2_learning_services/src/set_bool_server.cpp &
```

Paste the complete code:
```cpp
/**
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#include "ros2_learning_services/set_bool_server.hpp"

namespace ros2_learning_services
{

SetBoolServer::SetBoolServer()
: Node("set_bool_server_cpp"), is_run_mode_enabled_(false)
{
  service_ = this->create_service<example_interfaces::srv::SetBool>(
    "/robot/set_run_mode",
    std::bind(&SetBoolServer::handle_set_run_mode, this,
      std::placeholders::_1, std::placeholders::_2));

  service_alias_ = this->create_service<example_interfaces::srv::SetBool>(
    "/robot/set_mode",
    std::bind(&SetBoolServer::handle_set_run_mode, this,
      std::placeholders::_1, std::placeholders::_2));

  RCLCPP_INFO(this->get_logger(),
    "SetBoolServer online (C++). Exposing services: '/robot/set_run_mode' & '/robot/set_mode'");
  RCLCPP_INFO(this->get_logger(),
    "Initial run mode state: %s", is_run_mode_enabled_ ? "true" : "false");
}

void SetBoolServer::handle_set_run_mode(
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

}  // namespace ros2_learning_services

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<ros2_learning_services::SetBoolServer>();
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
Lesson 03: Robot Mode Service Server with State Machine
Manages robot operating states: IDLE, RUNNING, PAUSED, STOPPED.
Uses standard ROS 2 services:
- SetBool on '/robot/set_run_mode' (True = START/RUN, False = STOP)
- Trigger on '/robot/pause_mode' (PAUSE transition)
- Trigger on '/robot/resume_mode' (RESUME transition)
- Trigger on '/robot/reset_mode' (RESET to IDLE)

Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
"""

import rclpy
from rclpy.executors import ExternalShutdownException
from rclpy.node import Node
from example_interfaces.srv import SetBool, Trigger


class RobotModeServer(Node):
    def __init__(self):
        super().__init__('robot_mode_service')

        # State machine states: IDLE, RUNNING, PAUSED, STOPPED
        self.current_state = 'IDLE'

        # Service for START (True) and STOP (False)
        self.set_mode_srv = self.create_service(
            SetBool,
            '/robot/set_run_mode',
            self._handle_set_run_mode
        )
        # Convenience alias for /robot/set_mode
        self.set_mode_alias_srv = self.create_service(
            SetBool,
            '/robot/set_mode',
            self._handle_set_run_mode
        )

        # Service for PAUSE
        self.pause_srv = self.create_service(
            Trigger,
            '/robot/pause_mode',
            self._handle_pause_mode
        )

        # Service for RESUME
        self.resume_srv = self.create_service(
            Trigger,
            '/robot/resume_mode',
            self._handle_resume_mode
        )

        # Service for RESET
        self.reset_srv = self.create_service(
            Trigger,
            '/robot/reset_mode',
            self._handle_reset_mode
        )

        self.get_logger().info(f"RobotModeServer initialized. Current state: [{self.current_state}]")
        self.get_logger().info("Services available: /robot/set_run_mode, /robot/pause_mode, /robot/resume_mode, /robot/reset_mode")

    def _handle_set_run_mode(self, request: SetBool.Request, response: SetBool.Response):
        desired_active = request.data

        if desired_active:  # Command: START
            if self.current_state in ('IDLE', 'PAUSED'):
                self.current_state = 'RUNNING'
                response.success = True
                response.message = f"Transition successful. State is now [{self.current_state}]."
                self.get_logger().info(response.message)
            elif self.current_state == 'RUNNING':
                response.success = False
                response.message = "Robot is already in [RUNNING] state."
                self.get_logger().warn(response.message)
            else:  # STOPPED
                response.success = False
                response.message = "Cannot transition directly from [STOPPED] to [RUNNING]. Must RESET first."
                self.get_logger().error(response.message)
        else:  # Command: STOP
            if self.current_state in ('RUNNING', 'PAUSED'):
                self.current_state = 'STOPPED'
                response.success = True
                response.message = f"Robot brought to immediate stop. State is now [{self.current_state}]."
                self.get_logger().info(response.message)
            elif self.current_state == 'STOPPED':
                response.success = False
                response.message = "Robot is already in [STOPPED] state."
                self.get_logger().warn(response.message)
            else:  # IDLE
                self.current_state = 'STOPPED'
                response.success = True
                response.message = f"Robot stopped from IDLE. State is now [{self.current_state}]."
                self.get_logger().info(response.message)

        return response

    def _handle_pause_mode(self, request: Trigger.Request, response: Trigger.Response):
        if self.current_state == 'RUNNING':
            self.current_state = 'PAUSED'
            response.success = True
            response.message = "Robot mission PAUSED."
            self.get_logger().info(response.message)
        elif self.current_state == 'PAUSED':
            response.success = False
            response.message = "Robot is already in [PAUSED] state. Use RESUME or START to continue."
            self.get_logger().warn(response.message)
        else:
            response.success = False
            response.message = f"Cannot PAUSE while in [{self.current_state}] state. Robot must be [RUNNING]."
            self.get_logger().warn(response.message)
        return response

    def _handle_resume_mode(self, request: Trigger.Request, response: Trigger.Response):
        if self.current_state == 'PAUSED':
            self.current_state = 'RUNNING'
            response.success = True
            response.message = f"Transition successful. State is now [{self.current_state}]."
            self.get_logger().info(response.message)
        elif self.current_state == 'RUNNING':
            response.success = False
            response.message = "Robot is already in [RUNNING] state."
            self.get_logger().warn(response.message)
        else:
            response.success = False
            response.message = f"Cannot RESUME from [{self.current_state}]. Robot must be in [PAUSED] state."
            self.get_logger().error(response.message)
        return response

    def _handle_reset_mode(self, request: Trigger.Request, response: Trigger.Response):
        if self.current_state == 'RUNNING':
            response.success = False
            response.message = "Safety violation: Cannot RESET while robot is actively RUNNING! Stop first."
            self.get_logger().error(response.message)
        else:
            self.current_state = 'IDLE'
            response.success = True
            response.message = "Robot state machine RESET to [IDLE]."
            self.get_logger().info(response.message)
        return response


def main(args=None):
    rclpy.init(args=args)
    node = RobotModeServer()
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

### Step 3.8: C++ Robot Mode State Machine Service (`include/ros2_learning_services/robot_mode_service.hpp` & `src/robot_mode_service.cpp`)

#### Header File (`include/ros2_learning_services/robot_mode_service.hpp`)

Create the header file:
```bash
mkdir -p ~/ros2_basics_ws/src/ros2_learning_services/include/ros2_learning_services
touch ~/ros2_basics_ws/src/ros2_learning_services/include/ros2_learning_services/robot_mode_service.hpp
gedit ~/ros2_basics_ws/src/ros2_learning_services/include/ros2_learning_services/robot_mode_service.hpp &
```

Paste the complete header:
```cpp
/**
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#pragma once

#include <memory>
#include <string>
#include "rclcpp/rclcpp.hpp"
#include "example_interfaces/srv/set_bool.hpp"
#include "example_interfaces/srv/trigger.hpp"

namespace ros2_learning_services
{

class RobotModeServer : public rclcpp::Node
{
public:
  RobotModeServer();

private:
  void handle_set_run_mode(
    const std::shared_ptr<example_interfaces::srv::SetBool::Request> request,
    std::shared_ptr<example_interfaces::srv::SetBool::Response> response);

  void handle_pause_mode(
    const std::shared_ptr<example_interfaces::srv::Trigger::Request> request,
    std::shared_ptr<example_interfaces::srv::Trigger::Response> response);

  void handle_resume_mode(
    const std::shared_ptr<example_interfaces::srv::Trigger::Request> request,
    std::shared_ptr<example_interfaces::srv::Trigger::Response> response);

  void handle_reset_mode(
    const std::shared_ptr<example_interfaces::srv::Trigger::Request> request,
    std::shared_ptr<example_interfaces::srv::Trigger::Response> response);

  rclcpp::Service<example_interfaces::srv::SetBool>::SharedPtr set_mode_srv_;
  rclcpp::Service<example_interfaces::srv::SetBool>::SharedPtr set_mode_alias_srv_;
  rclcpp::Service<example_interfaces::srv::Trigger>::SharedPtr pause_srv_;
  rclcpp::Service<example_interfaces::srv::Trigger>::SharedPtr resume_srv_;
  rclcpp::Service<example_interfaces::srv::Trigger>::SharedPtr reset_srv_;
  std::string current_state_;
};

}  // namespace ros2_learning_services
```

#### Implementation File (`src/robot_mode_service.cpp`)

Create the source file:
```bash
mkdir -p ~/ros2_basics_ws/src/ros2_learning_services/src
touch ~/ros2_basics_ws/src/ros2_learning_services/src/robot_mode_service.cpp
gedit ~/ros2_basics_ws/src/ros2_learning_services/src/robot_mode_service.cpp &
```

Paste the complete code:
```cpp
/**
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#include "ros2_learning_services/robot_mode_service.hpp"

namespace ros2_learning_services
{

RobotModeServer::RobotModeServer()
: Node("robot_mode_service_cpp"), current_state_("IDLE")
{
  set_mode_srv_ = this->create_service<example_interfaces::srv::SetBool>(
    "/robot/set_run_mode",
    std::bind(&RobotModeServer::handle_set_run_mode, this, std::placeholders::_1, std::placeholders::_2));

  set_mode_alias_srv_ = this->create_service<example_interfaces::srv::SetBool>(
    "/robot/set_mode",
    std::bind(&RobotModeServer::handle_set_run_mode, this, std::placeholders::_1, std::placeholders::_2));

  pause_srv_ = this->create_service<example_interfaces::srv::Trigger>(
    "/robot/pause_mode",
    std::bind(&RobotModeServer::handle_pause_mode, this, std::placeholders::_1, std::placeholders::_2));

  resume_srv_ = this->create_service<example_interfaces::srv::Trigger>(
    "/robot/resume_mode",
    std::bind(&RobotModeServer::handle_resume_mode, this, std::placeholders::_1, std::placeholders::_2));

  reset_srv_ = this->create_service<example_interfaces::srv::Trigger>(
    "/robot/reset_mode",
    std::bind(&RobotModeServer::handle_reset_mode, this, std::placeholders::_1, std::placeholders::_2));

  RCLCPP_INFO(this->get_logger(), "RobotModeServer (C++) initialized. Current state: [%s]", current_state_.c_str());
}

void RobotModeServer::handle_set_run_mode(
  const std::shared_ptr<example_interfaces::srv::SetBool::Request> request,
  std::shared_ptr<example_interfaces::srv::SetBool::Response> response)
{
  if (request->data) {  // START
    if (current_state_ == "IDLE" || current_state_ == "PAUSED") {
      current_state_ = "RUNNING";
      response->success = true;
      response->message = "Transition successful. State is now [RUNNING].";
      RCLCPP_INFO(this->get_logger(), "%s", response->message.c_str());
    } else if (current_state_ == "RUNNING") {
      response->success = false;
      response->message = "Robot is already in [RUNNING] state.";
      RCLCPP_WARN(this->get_logger(), "\033[1;33m%s\033[0m", response->message.c_str());
    } else {  // STOPPED
      response->success = false;
      response->message = "Cannot transition directly from [STOPPED] to [RUNNING]. Must RESET first.";
      RCLCPP_ERROR(this->get_logger(), "\033[1;31m%s\033[0m", response->message.c_str());
    }
  } else {  // STOP
    if (current_state_ == "STOPPED") {
      response->success = false;
      response->message = "Robot is already in [STOPPED] state.";
      RCLCPP_WARN(this->get_logger(), "\033[1;33m%s\033[0m", response->message.c_str());
    } else {
      current_state_ = "STOPPED";
      response->success = true;
      response->message = "Robot brought to immediate stop. State is now [STOPPED].";
      RCLCPP_INFO(this->get_logger(), "%s", response->message.c_str());
    }
  }
}

void RobotModeServer::handle_pause_mode(
  const std::shared_ptr<example_interfaces::srv::Trigger::Request> /*request*/,
  std::shared_ptr<example_interfaces::srv::Trigger::Response> response)
{
  if (current_state_ == "RUNNING") {
    current_state_ = "PAUSED";
    response->success = true;
    response->message = "Robot mission PAUSED.";
    RCLCPP_INFO(this->get_logger(), "%s", response->message.c_str());
  } else if (current_state_ == "PAUSED") {
    response->success = false;
    response->message = "Robot is already in [PAUSED] state. Use RESUME or START to continue.";
    RCLCPP_WARN(this->get_logger(), "\033[1;33m%s\033[0m", response->message.c_str());
  } else {
    response->success = false;
    response->message = "Cannot PAUSE while in [" + current_state_ + "] state. Robot must be [RUNNING].";
    RCLCPP_WARN(this->get_logger(), "\033[1;33m%s\033[0m", response->message.c_str());
  }
}

void RobotModeServer::handle_resume_mode(
  const std::shared_ptr<example_interfaces::srv::Trigger::Request> /*request*/,
  std::shared_ptr<example_interfaces::srv::Trigger::Response> response)
{
  if (current_state_ == "PAUSED") {
    current_state_ = "RUNNING";
    response->success = true;
    response->message = "Transition successful. State is now [RUNNING].";
    RCLCPP_INFO(this->get_logger(), "%s", response->message.c_str());
  } else if (current_state_ == "RUNNING") {
    response->success = false;
    response->message = "Robot is already in [RUNNING] state.";
    RCLCPP_WARN(this->get_logger(), "\033[1;33m%s\033[0m", response->message.c_str());
  } else {
    response->success = false;
    response->message = "Cannot RESUME from [" + current_state_ + "]. Robot must be in [PAUSED] state.";
    RCLCPP_ERROR(this->get_logger(), "\033[1;31m%s\033[0m", response->message.c_str());
  }
}

void RobotModeServer::handle_reset_mode(
  const std::shared_ptr<example_interfaces::srv::Trigger::Request> /*request*/,
  std::shared_ptr<example_interfaces::srv::Trigger::Response> response)
{
  if (current_state_ == "RUNNING") {
    response->success = false;
    response->message = "Safety violation: Cannot RESET while robot is actively RUNNING! Stop first.";
    RCLCPP_ERROR(this->get_logger(), "\033[1;31m%s\033[0m", response->message.c_str());
  } else {
    current_state_ = "IDLE";
    response->success = true;
    response->message = "Robot state machine RESET to [IDLE].";
    RCLCPP_INFO(this->get_logger(), "%s", response->message.c_str());
  }
}

}  // namespace ros2_learning_services

int main(int argc, char * argv[])
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<ros2_learning_services::RobotModeServer>();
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
Lesson 03: Robot Mode Client
Sends commands (START, STOP, PAUSE, RESUME, RESET) to the RobotModeServer.

Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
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
        cmd = cmd.upper()
        if cmd == 'START':
            return self._call_set_mode(True)
        elif cmd == 'STOP':
            return self._call_set_mode(False)
        elif cmd == 'PAUSE':
            return self._call_trigger(self.cli_pause, '/robot/pause_mode')
        elif cmd == 'RESUME':
            return self._call_trigger(self.cli_resume, '/robot/resume_mode')
        elif cmd == 'RESET':
            return self._call_trigger(self.cli_reset, '/robot/reset_mode')
        else:
            self.get_logger().error(
                f"Unknown command '{cmd}'. Supported: START, STOP, PAUSE, RESUME, RESET"
            )
            return None

    def _call_set_mode(self, activate: bool):
        if not self.cli_set_mode.wait_for_service(timeout_sec=2.0):
            self.get_logger().error("Service /robot/set_run_mode unavailable!")
            return None
        req = SetBool.Request()
        req.data = activate
        return self.cli_set_mode.call_async(req)

    def _call_trigger(self, client, srv_name: str):
        if not client.wait_for_service(timeout_sec=2.0):
            self.get_logger().error(f"Service {srv_name} unavailable!")
            return None
        req = Trigger.Request()
        return client.call_async(req)


def main(args=None):
    rclpy.init(args=args)
    client = RobotModeClient()

    cmd = sys.argv[1] if len(sys.argv) > 1 else 'START'
    future = client.send_command(cmd)

    if future:
        try:
            rclpy.spin_until_future_complete(client, future)
            resp = future.result()
            if resp:
                status_text = "SUCCESS" if resp.success else "FAILED"
                client.get_logger().info(f"[{status_text}] Response: {resp.message}")
            else:
                client.get_logger().error(f"Failed to receive response: {future.exception()}")
        except (KeyboardInterrupt, ExternalShutdownException):
            pass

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

### Step 3.10: C++ Robot Mode Client (`include/ros2_learning_services/robot_mode_client.hpp` & `src/robot_mode_client.cpp`)

#### Header File (`include/ros2_learning_services/robot_mode_client.hpp`)

Create the header file:
```bash
mkdir -p ~/ros2_basics_ws/src/ros2_learning_services/include/ros2_learning_services
touch ~/ros2_basics_ws/src/ros2_learning_services/include/ros2_learning_services/robot_mode_client.hpp
gedit ~/ros2_basics_ws/src/ros2_learning_services/include/ros2_learning_services/robot_mode_client.hpp &
```

Paste the complete header:
```cpp
/**
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#pragma once

#include <memory>
#include <string>
#include "rclcpp/rclcpp.hpp"
#include "example_interfaces/srv/set_bool.hpp"
#include "example_interfaces/srv/trigger.hpp"

namespace ros2_learning_services
{

class RobotModeClient : public rclcpp::Node
{
public:
  RobotModeClient();
  bool send_command(const std::string & command);

private:
  rclcpp::Client<example_interfaces::srv::SetBool>::SharedPtr set_mode_cli_;
  rclcpp::Client<example_interfaces::srv::Trigger>::SharedPtr pause_cli_;
  rclcpp::Client<example_interfaces::srv::Trigger>::SharedPtr resume_cli_;
  rclcpp::Client<example_interfaces::srv::Trigger>::SharedPtr reset_cli_;
};

}  // namespace ros2_learning_services
```

#### Implementation File (`src/robot_mode_client.cpp`)

Create the source file:
```bash
mkdir -p ~/ros2_basics_ws/src/ros2_learning_services/src
touch ~/ros2_basics_ws/src/ros2_learning_services/src/robot_mode_client.cpp
gedit ~/ros2_basics_ws/src/ros2_learning_services/src/robot_mode_client.cpp &
```

Paste the complete code:
```cpp
/**
 * Author: Rahul Ramasamy
 * Email: rahul.r.joshua123@gmail.com
 * GitHub: https://github.com/rahul-r-joshua
 * Portfolio: https://rahul-r-joshua.github.io/portfolio/
 */

#include <algorithm>
#include <cctype>
#include <chrono>
#include <iostream>
#include "ros2_learning_services/robot_mode_client.hpp"

using namespace std::chrono_literals;

namespace ros2_learning_services
{

RobotModeClient::RobotModeClient()
: Node("robot_mode_client_cpp")
{
  set_mode_cli_ = this->create_client<example_interfaces::srv::SetBool>("/robot/set_run_mode");
  pause_cli_ = this->create_client<example_interfaces::srv::Trigger>("/robot/pause_mode");
  resume_cli_ = this->create_client<example_interfaces::srv::Trigger>("/robot/resume_mode");
  reset_cli_ = this->create_client<example_interfaces::srv::Trigger>("/robot/reset_mode");
}

bool RobotModeClient::send_command(const std::string & command_in)
{
  std::string command = command_in;
  std::transform(command.begin(), command.end(), command.begin(),
    [](unsigned char c) { return static_cast<char>(std::toupper(c)); });

  RCLCPP_INFO(this->get_logger(), "Sending command (C++): %s", command.c_str());

  if (command == "START" || command == "STOP") {
    if (!set_mode_cli_->wait_for_service(2s)) {
      RCLCPP_ERROR(this->get_logger(), "Service /robot/set_run_mode not available.");
      return false;
    }
    auto req = std::make_shared<example_interfaces::srv::SetBool::Request>();
    req->data = (command == "START");
    auto future = set_mode_cli_->async_send_request(req);
    if (rclcpp::spin_until_future_complete(this->get_node_base_interface(), future) ==
      rclcpp::FutureReturnCode::SUCCESS)
    {
      auto res = future.get();
      RCLCPP_INFO(this->get_logger(), "[RESPONSE] Success: %s | Message: %s",
        res->success ? "True" : "False", res->message.c_str());
      return res->success;
    }
  } else {
    rclcpp::Client<example_interfaces::srv::Trigger>::SharedPtr cli;
    if (command == "PAUSE") cli = pause_cli_;
    else if (command == "RESUME") cli = resume_cli_;
    else if (command == "RESET") cli = reset_cli_;
    else {
      RCLCPP_ERROR(this->get_logger(), "Unknown command: %s", command.c_str());
      return false;
    }

    if (!cli->wait_for_service(2s)) {
      RCLCPP_ERROR(this->get_logger(), "Service not available for command: %s", command.c_str());
      return false;
    }
    auto req = std::make_shared<example_interfaces::srv::Trigger::Request>();
    auto future = cli->async_send_request(req);
    if (rclcpp::spin_until_future_complete(this->get_node_base_interface(), future) ==
      rclcpp::FutureReturnCode::SUCCESS)
    {
      auto res = future.get();
      RCLCPP_INFO(this->get_logger(), "[RESPONSE] Success: %s | Message: %s",
        res->success ? "True" : "False", res->message.c_str());
      return res->success;
    }
  }
  return false;
}

}  // namespace ros2_learning_services

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  std::string command = (argc >= 2) ? argv[1] : "START";
  auto client = std::make_shared<ros2_learning_services::RobotModeClient>();
  bool ok = client->send_command(command);
  rclcpp::shutdown();
  return ok ? 0 : 1;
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
<!--
  Author: Rahul Ramasamy
  Email: rahul.r.joshua123@gmail.com
  GitHub: https://github.com/rahul-r-joshua
  Portfolio: https://rahul-r-joshua.github.io/portfolio/
-->
<package format="3">
  <name>ros2_learning_services</name>
  <version>1.0.0</version>
  <description>Lesson 03: ROS 2 Services, Clients, and State Machine fundamentals</description>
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
# Author: Rahul Ramasamy
# Email: rahul.r.joshua123@gmail.com
# GitHub: https://github.com/rahul-r-joshua
# Portfolio: https://rahul-r-joshua.github.io/portfolio/

cmake_minimum_required(VERSION 3.8)
project(ros2_learning_services)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# Find dependencies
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
ament_target_dependencies(calculator_server_cpp
  rclcpp
  example_interfaces
)

add_executable(calculator_client_cpp src/calculator_client.cpp)
ament_target_dependencies(calculator_client_cpp
  rclcpp
  example_interfaces
)

add_executable(robot_mode_service_cpp src/robot_mode_service.cpp)
ament_target_dependencies(robot_mode_service_cpp
  rclcpp
  example_interfaces
)

add_executable(robot_mode_client_cpp src/robot_mode_client.cpp)
ament_target_dependencies(robot_mode_client_cpp
  rclcpp
  example_interfaces
)

add_executable(set_bool_server_cpp src/set_bool_server.cpp)
ament_target_dependencies(set_bool_server_cpp
  rclcpp
  example_interfaces
)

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
  ament_target_dependencies(safe_mode_client_cpp
    rclcpp
    example_interfaces
  )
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
*What this checks:* Lists every runnable Python and C++ program installed in `ros2_learning_services` so you can confirm the build succeeded.

*Expected Output:*
```text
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
ros2_learning_services safe_mode_client
ros2_learning_services safe_mode_client_cpp
ros2_learning_services safe_mode_client_py
ros2_learning_services set_bool_server
ros2_learning_services set_bool_server_cpp
ros2_learning_services set_bool_server_py
```
*What the output means:* Every line is `<package_name> <executable_name>`. All 18 servers and clients are built and ready to launch with `ros2 run`.

---

## 🚀 Stage 6: Running & Cross-Language Verification

### Scenario A: Python Server $\leftrightarrow$ Python Client
**Terminal 1:**
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_services calculator_server_py
```
*What this runs:* Starts the Python calculator service server on `/add_two_ints` and waits quietly for addition requests from clients.

*Expected Output (Terminal 1):*
```text
[INFO] [<timestamp>] [calculator_server]: Calculator Service Server ready on service 'add_two_ints'.
[INFO] [<timestamp>] [calculator_server]: Received Request: a=7, b=14 -> Returning sum=21
```
*What the output means:* The first line appears right away when the server opens for business; the second line appears as soon as Terminal 2 asks it to add `7 + 14`.

**Terminal 2:**
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_services calculator_client_py 7 14
```
*What this runs:* Runs the Python client once, sends `a=7` and `b=14` to `/add_two_ints`, prints the answer, and exits.

*Expected Output (Terminal 2):*
```text
[INFO] [<timestamp>] [calculator_client]: Sending request: 7 + 14...
[INFO] [<timestamp>] [calculator_client]: Response Received: 7 + 14 = 21
```
*What the output means:* Unlike topics that stream forever, a service client sends one question (`7 + 14`), waits for the server's answer (`21`), prints it, and finishes.

---

### Scenario B: C++ Server $\leftrightarrow$ C++ Client

> [!CAUTION]
> **Stop Scenario A's Server First**
>
> Both `calculator_server_py` and `calculator_server_cpp` expose `/add_two_ints`. Press **`Ctrl+C`** in Terminal 1 to stop `calculator_server_py` before starting `calculator_server_cpp`.

**Terminal 1:**
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_services calculator_server_cpp
```
*What this runs:* Starts the C++ calculator server on `/add_two_ints`, ready to compute sums for any client.

*Expected Output (Terminal 1):*
```text
[INFO] [<timestamp>] [calculator_server_cpp]: Calculator Service Server (C++) ready on 'add_two_ints'.
[INFO] [<timestamp>] [calculator_server_cpp]: Received Request (C++): a=100, b=250 -> Returning sum=350
```
*What the output means:* The C++ server announces it is online and then logs each incoming addition request it solves (`100 + 250 = 350`).

**Terminal 2:**
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_services calculator_client_cpp 100 250
```
*What this runs:* Runs the C++ client once, sending `100` and `250` to `/add_two_ints` and printing the sum returned by Terminal 1.

*Expected Output (Terminal 2):*
```text
[INFO] [<timestamp>] [calculator_client_cpp]: Calculator Client (C++) waiting for 'add_two_ints' service...
[INFO] [<timestamp>] [calculator_client_cpp]: Sending request (C++): a=100, b=250
[INFO] [<timestamp>] [calculator_client_cpp]: Received response (C++): Sum = 350
```
*What the output means:* First the client checks that `/add_two_ints` exists, then sends `(100, 250)`, receives `350`, and exits cleanly.

---

### Scenario C: Cross-Language Interoperability
ROS 2 uses DDS message serialization over the network. Language boundaries are completely transparent:

> [!TIP]
> **State Machine Persistence Between Tests**
>
> The `RobotModeService` maintains internal state across calls. If a test sequence leaves the server in the `STOPPED` state, running a new sequence starting with `start` will be rejected (`Cannot transition directly from [STOPPED] to [RUNNING]. Must RESET first.`). Always issue the `reset` command at the end of a test, or restart the server node before starting a new test run.

#### Test 1: Python Client calling C++ Server
**Terminal 1 (C++ Server):**
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_services robot_mode_service_cpp
```
*What this runs:* Starts the C++ robot state machine server, beginning in `[IDLE]` and exposing `/robot/set_run_mode`, `/robot/set_mode`, `/robot/pause_mode`, `/robot/resume_mode`, and `/robot/reset_mode`.

*Expected Output (Terminal 1):*
```text
[INFO] [<timestamp>] [robot_mode_service_cpp]: RobotModeServer (C++) initialized. Current state: [IDLE]
[INFO] [<timestamp>] [robot_mode_service_cpp]: Transition successful. State is now [RUNNING].
```
*What the output means:* At startup it reports `[IDLE]`; each time Terminal 2 sends a valid command below, the server logs the new state (`[RUNNING]`, `[PAUSED]`, `[STOPPED]`, `[IDLE]`).

**Terminal 2 (Python Client):**
Run each transition command sequentially:

```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_services robot_mode_client_py start
```
*What this runs:* Sends a `START` (`SetBool` `data=True`) request from Python to the C++ server to move the robot from `IDLE` to `RUNNING`.

*Expected Output:*
```text
[INFO] [<timestamp>] [robot_mode_client]: [SUCCESS] Response: Transition successful. State is now [RUNNING].
```
*What the output means:* `[SUCCESS]` means the C++ server accepted the transition and the robot is now in `[RUNNING]`.

```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_services robot_mode_client_py pause
```
*What this runs:* Calls `/robot/pause_mode` from Python to pause the running robot.

*Expected Output:*
```text
[INFO] [<timestamp>] [robot_mode_client]: [SUCCESS] Response: Robot mission PAUSED.
```
*What the output means:* The C++ server confirmed the mission is now `PAUSED` (note: this only works because we ran `start` first!).

```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_services robot_mode_client_py resume
```
*What this runs:* Calls `/robot/resume_mode` from Python to return the paused robot back to `RUNNING`.

*Expected Output:*
```text
[INFO] [<timestamp>] [robot_mode_client]: [SUCCESS] Response: Transition successful. State is now [RUNNING].
```
*What the output means:* Resuming succeeded and moved the state machine from `PAUSED` back to `[RUNNING]`.

```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_services robot_mode_client_py stop
```
*What this runs:* Sends a `STOP` (`SetBool` `data=False`) request from Python to halt the robot.

*Expected Output:*
```text
[INFO] [<timestamp>] [robot_mode_client]: [SUCCESS] Response: Robot brought to immediate stop. State is now [STOPPED].
```
*What the output means:* The robot is now safely `[STOPPED]`—from here, `start` will be blocked until you run `reset`.

```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_services robot_mode_client_py reset
```
*What this runs:* Calls `/robot/reset_mode` from Python to clear the `STOPPED` state and return the robot to `IDLE`.

*Expected Output:*
```text
[INFO] [<timestamp>] [robot_mode_client]: [SUCCESS] Response: Robot state machine RESET to [IDLE].
```
*What the output means:* The state machine is back in `[IDLE]`, ready for a fresh cycle.

#### Test 2: C++ Client calling Python Server

> [!CAUTION]
> **Stop the C++ Mode Server First**
>
> Stop `robot_mode_service_cpp` in Terminal 1 (`Ctrl+C`) before starting `robot_mode_service_py`. Both register `/robot/set_run_mode` and the mode-transition services.

**Terminal 1 (Python Server):**
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_services robot_mode_service_py
```
*What this runs:* Starts the Python robot state machine server in `[IDLE]`, ready to receive requests from the C++ client.

*Expected Output (Terminal 1):*
```text
[INFO] [<timestamp>] [robot_mode_service]: RobotModeServer initialized. Current state: [IDLE]
[INFO] [<timestamp>] [robot_mode_service]: Services available: /robot/set_run_mode, /robot/pause_mode, /robot/resume_mode, /robot/reset_mode
```
*What the output means:* The Python server is ready on all four mode services and will log each transition as Terminal 2 sends commands.

**Terminal 2 (C++ Client):**
Run each transition command sequentially:

```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_services robot_mode_client_cpp start
```
*What this runs:* Sends `START` from the C++ client to the Python server to move from `IDLE` to `RUNNING`.

*Expected Output:*
```text
[INFO] [<timestamp>] [robot_mode_client_cpp]: Sending command (C++): START
[INFO] [<timestamp>] [robot_mode_client_cpp]: [RESPONSE] Success: True | Message: Transition successful. State is now [RUNNING].
```
*What the output means:* `Success: True` confirms the C++ client and Python server talked cleanly and entered `[RUNNING]`.

```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_services robot_mode_client_cpp pause
```
*What this runs:* Sends `PAUSE` from the C++ client to pause the Python server's active mission.

*Expected Output:*
```text
[INFO] [<timestamp>] [robot_mode_client_cpp]: Sending command (C++): PAUSE
[INFO] [<timestamp>] [robot_mode_client_cpp]: [RESPONSE] Success: True | Message: Robot mission PAUSED.
```
*What the output means:* The Python server accepted the pause request and replied `Success: True`.

```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_services robot_mode_client_cpp resume
```
*What this runs:* Sends `RESUME` from the C++ client to continue running from the `PAUSED` state.

*Expected Output:*
```text
[INFO] [<timestamp>] [robot_mode_client_cpp]: Sending command (C++): RESUME
[INFO] [<timestamp>] [robot_mode_client_cpp]: [RESPONSE] Success: True | Message: Transition successful. State is now [RUNNING].
```
*What the output means:* The state machine moved back to `[RUNNING]` across the C++ $\rightarrow$ Python service call.

```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_services robot_mode_client_cpp stop
```
*What this runs:* Sends `STOP` from the C++ client to immediately stop the robot.

*Expected Output:*
```text
[INFO] [<timestamp>] [robot_mode_client_cpp]: Sending command (C++): STOP
[INFO] [<timestamp>] [robot_mode_client_cpp]: [RESPONSE] Success: True | Message: Robot brought to immediate stop. State is now [STOPPED].
```
*What the output means:* The server is now in `[STOPPED]`, locking out `start` until a `reset` is sent.

```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_services robot_mode_client_cpp reset
```
*What this runs:* Sends `RESET` from the C++ client to return the Python server from `STOPPED` back to `IDLE`.

*Expected Output:*
```text
[INFO] [<timestamp>] [robot_mode_client_cpp]: Sending command (C++): RESET
[INFO] [<timestamp>] [robot_mode_client_cpp]: [RESPONSE] Success: True | Message: Robot state machine RESET to [IDLE].
```
*What the output means:* The Python server is back in `[IDLE]` and ready for another test run.

---

### Scenario D: Inspecting Services via CLI
With `robot_mode_service_cpp` (or `robot_mode_service_py`) running in Terminal 1 in `[IDLE]`, run each inspection command in a new terminal:

#### 1. List Active Services
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 service list
```
*What this checks:* Lists every service currently available on the ROS 2 graph.

*Expected Output:*
```text
/robot/pause_mode
/robot/reset_mode
/robot/resume_mode
/robot/set_mode
/robot/set_run_mode
/robot_mode_service_cpp/describe_parameters
/robot_mode_service_cpp/get_parameter_types
/robot_mode_service_cpp/get_parameters
/robot_mode_service_cpp/list_parameters
/robot_mode_service_cpp/set_parameters
/robot_mode_service_cpp/set_parameters_atomically
```
*What the output means:* You see the 5 `/robot/*` services you created, plus ROS 2's built-in parameter services for the running server node.

#### 2. Query Service Type
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 service type /robot/set_run_mode
```
*What this checks:* Looks up which request/response message format `/robot/set_run_mode` expects.

*Expected Output:*
```text
example_interfaces/srv/SetBool
```
*What the output means:* It tells you `/robot/set_run_mode` uses the `SetBool` service format (so you know to pass `{data: true}` or `{data: false}`).

#### 3. Find Services by Type
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 service find example_interfaces/srv/SetBool
```
*What this checks:* Searches the ROS 2 graph for every active service that uses the `SetBool` format.

*Expected Output:*
```text
/robot/set_mode
/robot/set_run_mode
```
*What the output means:* Both `/robot/set_mode` and `/robot/set_run_mode` show up because the server registers both names as `SetBool` services.

#### 4. Inspect Service Interface Definition
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 interface show example_interfaces/srv/SetBool
```
*What this checks:* Prints the exact request and response fields inside `example_interfaces/srv/SetBool`.

*Expected Output:*
```text
# This is an example of a service to set a boolean value.
# This can be used for testing but a semantically meaningful
# one should be created to be built upon.

bool data # e.g. for hardware enabling / disabling
---
bool success   # indicate successful run of triggered service
string message # informational, e.g. for error messages
```
*What the output means:* Everything above `---` is what the client sends (`data`), and everything below `---` is what the server replies with (`success` and `message`).

#### 5. Option A: Call Run Mode Service via CLI
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 service call /robot/set_run_mode example_interfaces/srv/SetBool "{data: true}"
```
*What this runs:* Calls `/robot/set_run_mode` directly from the terminal with `data: true` (equivalent to sending `START`).

*Expected Output:*
```text
requester: making request: example_interfaces.srv.SetBool_Request(data=True)

response:
example_interfaces.srv.SetBool_Response(success=True, message='Transition successful. State is now [RUNNING].')
```
*What the output means:* The terminal itself acted as a one-shot client—showing the request it sent and the server's `success=True` reply (`[RUNNING]`).

#### 5. Option B: Call Mode Alias Service via CLI
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 service call /robot/set_mode example_interfaces/srv/SetBool "{data: true}"
```
*What this runs:* Calls the `/robot/set_mode` alias service directly from the terminal with `data: true` (use this instead of Option A, or run `reset` first if you already ran Option A).

*Expected Output (from `IDLE` on `robot_mode_service`):*
```text
requester: making request: example_interfaces.srv.SetBool_Request(data=True)

response:
example_interfaces.srv.SetBool_Response(success=True, message='Transition successful. State is now [RUNNING].')
```
*What the output means:* `/robot/set_mode` is an alias for `/robot/set_run_mode` and gives the same response (if you already ran Option A without resetting, it safely replies `success=False` because the robot is already `[RUNNING]`; if you run it against `set_bool_server` below, it replies `'Run mode ENABLED (data=True)...'`).

#### 5b. Run the Standalone `set_bool_server` (Python or C++)
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 run ros2_learning_services set_bool_server       # or set_bool_server_cpp
```
*What this runs:* Starts a simpler standalone `SetBool` server (stop `robot_mode_service*` first so they don't collide) that toggles run mode on `/robot/set_run_mode` and `/robot/set_mode`.

*Expected Output:*
```text
[INFO] [<timestamp>] [set_bool_server]: SetBoolServer online. Exposing services: '/robot/set_run_mode' & '/robot/set_mode' [example_interfaces/srv/SetBool]
[INFO] [<timestamp>] [set_bool_server]: Initial run mode state: False
[INFO] [<timestamp>] [set_bool_server]: [SERVICE CALL] Received data=True -> Run mode ENABLED.
```
*What the output means:* The first two lines print at startup (`False` = motors off); the third line prints when a client or `ros2 service call` sends `{data: true}`.

> [!IMPORTANT]
> **Keep Terminal 1 Actively Running**
>
> ROS 2 services are direct point-to-point server-client interactions. You must keep **Terminal 1** (`robot_mode_service` or `set_bool_server`) actively running before executing `ros2 service call` in Terminal 2 or 3. If Terminal 1 is not running, the command will block with `waiting for service to become available...`. Both `/robot/set_run_mode` and `/robot/set_mode` are supported as valid service endpoints in Lesson 03.

#### 6. Trigger Pause Service via CLI
```bash
source ~/ros2_basics_ws/install/setup.bash
ros2 service call /robot/pause_mode example_interfaces/srv/Trigger "{}"
```
*What this runs:* Calls `/robot/pause_mode` on `robot_mode_service*` with an empty `Trigger` request `"{}"` while the robot is in `RUNNING`.

*Expected Output:*
```text
requester: making request: example_interfaces.srv.Trigger_Request()

response:
example_interfaces.srv.Trigger_Response(success=True, message='Robot mission PAUSED.')
```
*What the output means:* `Trigger` requests take no input fields (`"{}"`), and the server responded `success=True` to confirm the mission is paused.

---

## ❓ Stage 7: Questions & Challenge Exercises

### Conceptual Review Questions
1. **Why must `START` be sent before `PAUSE`?**
   <details>
   <summary>Click to view answer</summary>

   The state machine initializes in `IDLE`. A robot cannot pause an action it hasn't begun. The state machine guards require the robot to be in `RUNNING` state before accepting a `PAUSE` command.
   </details>

2. **Why is calling a service synchronously (`call()`) dangerous inside a single-threaded node?**
   <details>
   <summary>Click to view answer</summary>

   If the server is unresponsive or takes time to process, `call()` blocks the execution thread. Because the single-threaded executor cannot process incoming callbacks while blocked, this can cause deadlocks if the service relies on incoming messages or timers.
   </details>

3. **What is the structural difference between a Topic message and a Service definition?**
   <details>
   <summary>Click to view answer</summary>

   A topic definition (`.msg`) contains only data fields. A service definition (`.srv`) is divided into two sections separated by `---`: request fields above the separator and response fields below it.
   </details>

### Challenge: Automated Safe Mode Sequence Client
Implement an automated sequence client that verifies the complete robot state machine:
1. Probes DDS for all 4 robot services (`/robot/set_run_mode`, `/robot/pause_mode`, `/robot/resume_mode`, `/robot/reset_mode`).
2. Issues `RESET` $\to$ `START` $\to$ `PAUSE` $\to$ `RESUME` $\to$ `STOP`.
3. Intentionally submits an invalid command (e.g., `START` directly from `STOPPED`) and confirms that the server defensively rejects it (`success=False`).

---

## 💡 Stage 8: Challenge Solution

> 💡 **Solutions & Run Commands:** See [solutions/README.md](solutions/README.md) for the complete Python & C++ `safe_mode_client` source code, build steps, and multi-terminal execution commands.

---

## 🛠️ Stage 9: Troubleshooting Guide

| Issue | Cause | Resolution |
|---|---|---|
| `Service /robot/set_run_mode not available, waiting again...` | Server node is not running or running on a different domain. | Check `ros2 service list`. Ensure both terminals use the same `ROS_DOMAIN_ID`. |
| `waiting for service to become available...` (calling `/robot/set_mode` or `/robot/set_run_mode`) | Server node (`robot_mode_service` or `set_bool_server`) is not running in Terminal 1. | Start Terminal 1 first, then run `ros2 service call /robot/set_mode example_interfaces/srv/SetBool "{data: true}"`. |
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
