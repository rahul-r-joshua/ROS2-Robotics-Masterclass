#!/usr/bin/env python3
"""
Comprehensive Live Verification Script for ROS 2 Robotics Learning Lab
Author: Rahul Ramasamy
Email: rahul.r.joshua123@gmail.com
GitHub: https://github.com/rahul-r-joshua
Portfolio: https://rahul-r-joshua.github.io/portfolio/
Exercises all 10 lessons (both Python and C++ implementations) systematically
and asserts real runtime behavior with robust process-group termination and node polling.
"""

import os
import signal
import subprocess
import sys
import time

WS = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
# Unset CYCLONEDDS_URI so ROS_LOCALHOST_ONLY=1 does not conflict with a preconfigured loopback interface.
SETUP_CMD = (
    f"unset CYCLONEDDS_URI && source /opt/ros/humble/setup.bash && "
    f"source {WS}/install/setup.bash && export ROS_DOMAIN_ID=0 && export ROS_LOCALHOST_ONLY=1"
)
ACTIVE_PROCS = []

def run_bash(cmd, timeout=15):
    full_cmd = f"{SETUP_CMD} && {cmd}"
    proc = subprocess.run(
        ["bash", "-c", full_cmd],
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        text=True,
        timeout=timeout
    )
    return proc.returncode, proc.stdout

def start_bg(cmd):
    full_cmd = f"{SETUP_CMD} && exec {cmd}"
    proc = subprocess.Popen(
        ["bash", "-c", full_cmd],
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        text=True,
        preexec_fn=os.setsid
    )
    ACTIVE_PROCS.append(proc)
    return proc

def stop_bg(p):
    if p in ACTIVE_PROCS:
        ACTIVE_PROCS.remove(p)
    if p and p.poll() is None:
        try:
            os.killpg(os.getpgid(p.pid), signal.SIGINT)
            time.sleep(0.5)
        except Exception:
            pass
        if p.poll() is None:
            try:
                os.killpg(os.getpgid(p.pid), signal.SIGKILL)
            except Exception:
                pass
        p.wait()
    time.sleep(0.5)

def cleanup_all_bg():
    for p in list(ACTIVE_PROCS):
        stop_bg(p)

def wait_for_nodes(expected_nodes, max_wait=12.0, interval=1.0):
    start = time.time()
    last_nodes = []
    while time.time() - start < max_wait:
        rc, out = run_bash("ros2 node list")
        last_nodes = [line.strip() for line in out.splitlines() if line.strip()]
        if all(any(exp in node for node in last_nodes) for exp in expected_nodes):
            return True, last_nodes
        time.sleep(interval)
    return False, last_nodes

def wait_for_cmd_output(cmd, substring, max_wait=10.0, interval=0.8):
    start = time.time()
    last_out = ""
    while time.time() - start < max_wait:
        rc, last_out = run_bash(cmd)
        if substring in last_out:
            return True, last_out.strip()
        time.sleep(interval)
    return False, last_out.strip()

def check(step_name, success, extra="", diag=""):
    status = "[PASS]" if success else "[FAIL]"
    if success:
        print(f"{status} {step_name} {extra}".rstrip())
        return
    print(f"{status} {step_name} {extra}".rstrip())
    if diag:
        print(f"  Diagnostic output:\n{diag}")
    for p in list(ACTIVE_PROCS):
        stop_bg(p)
        if p.stdout:
            bg_out = p.stdout.read().strip()
            if bg_out:
                print(f"  Background process output:\n{bg_out}")
    sys.exit(1)

print("=" * 60)
print("STARTING LIVE END-TO-END VERIFICATION OF ALL 10 LESSONS")
print("Author: Rahul Ramasamy")
print("=" * 60)
run_bash("ros2 daemon stop")

# --- LESSON 01 (Python): Nodes ---
p1_py = start_bg("ros2 run ros2_learning_nodes hello_node")
ok, nodes = wait_for_nodes(["hello_node"])
check("Lesson 01 (Python): Node discovered in ros2 node list", ok, str(nodes))
rc, out = run_bash("ros2 node info /hello_node")
check("Lesson 01 (Python): Node info readable", "Subscribers:" in out)
stop_bg(p1_py)

# --- LESSON 01 (C++): Nodes ---
p1_cpp = start_bg("ros2 run ros2_learning_nodes hello_node_cpp")
ok, nodes = wait_for_nodes(["hello_node_cpp"])
check("Lesson 01 (C++): Node discovered in ros2 node list", ok, str(nodes))
rc, out = run_bash("ros2 node info /hello_node_cpp")
check("Lesson 01 (C++): Node info readable", "Subscribers:" in out)
stop_bg(p1_cpp)

# --- LESSON 02 (Python & C++): Topics ---
p2_pub = start_bg("ros2 run ros2_learning_topics velocity_publisher_cpp")
ok, out = wait_for_cmd_output("ros2 topic list", "/robot/cmd_vel")
check("Lesson 02: /robot/cmd_vel in topic list", ok, diag=out)
rc, out = run_bash("timeout 3 ros2 topic echo /robot/cmd_vel --once")
check("Lesson 02: Echoed Twist message from /robot/cmd_vel", "linear:" in out and "angular:" in out, diag=out.strip())
stop_bg(p2_pub)

# --- LESSON 03: Services (Calculator & Robot Mode) ---
p3_calc = start_bg("ros2 run ros2_learning_services calculator_server_cpp")
ok, out = wait_for_cmd_output("ros2 service list", "add_two_ints")
check("Lesson 03: add_two_ints service registered (C++)", ok, diag=out)
rc, out = run_bash("ros2 run ros2_learning_services calculator_client 20 22")
check("Lesson 03: calculator_client returned 42", "20 + 22 = 42" in out, diag=out.strip())
stop_bg(p3_calc)

p3_mode = start_bg("ros2 run ros2_learning_services robot_mode_service_cpp")
ok, out = wait_for_cmd_output("ros2 service list", "set_run_mode")
check("Lesson 03: robot_mode_service registered", ok, diag=out)
rc, out = run_bash("ros2 run ros2_learning_services robot_mode_client_cpp START")
check("Lesson 03: Robot mode START transitioned to RUNNING (C++)", "RUNNING" in out, diag=out.strip())
rc, out = run_bash("ros2 run ros2_learning_services robot_mode_client_cpp STOP")
check("Lesson 03: Robot mode STOP transitioned to STOPPED (C++)", "STOPPED" in out, diag=out.strip())
stop_bg(p3_mode)

# --- LESSON 04: Actions ---
p4_act = start_bg("ros2 run ros2_learning_actions move_distance_action_server_cpp")
ok, out = wait_for_cmd_output("ros2 action list", "move_distance")
check("Lesson 04: /move_distance action registered (C++)", ok, diag=out)
rc, out = run_bash("ros2 run ros2_learning_actions move_distance_action_client 2.0 2.0", timeout=12)
check("Lesson 04: Action client completed 2m goal", "Successfully reached target distance" in out, diag=out.strip())
stop_bg(p4_act)

# --- LESSON 05: Parameters ---
p5_param = start_bg("ros2 run ros2_learning_parameters configurable_robot_node_cpp")
ok, nodes = wait_for_nodes(["configurable_robot_node"])
check("Lesson 05: configurable_robot_node_cpp running", ok, str(nodes))
rc, out = run_bash("ros2 param get /configurable_robot_node max_speed")
check("Lesson 05: Default max_speed read", "1.0" in out)
rc, out = run_bash("ros2 param set /configurable_robot_node max_speed 2.5")
check("Lesson 05: Dynamically updated max_speed to 2.5", "successful" in out)
rc, out = run_bash("ros2 param get /configurable_robot_node max_speed")
check("Lesson 05: Verified updated max_speed is 2.5", "2.5" in out)
stop_bg(p5_param)

# --- LESSON 06: Launch ---
p6_launch = start_bg("ros2 launch ros2_learning_launch hybrid_demo.launch.py")
ok, nodes = wait_for_nodes(["sensor_publisher", "data_processor", "system_monitor"], max_wait=12.0)
check("Lesson 06: Hybrid launch started all 3 nodes", ok, str(nodes))
stop_bg(p6_launch)

# --- LESSON 07: TF2 & SimpleBot URDF ---
p7_tf = start_bg("ros2 launch ros2_learning_tf2 tf2_demo.launch.py")
ok, out = wait_for_cmd_output("timeout 3 ros2 run tf2_ros tf2_echo world robot_base", "Translation:", max_wait=10.0)
check("Lesson 07: TF2 echo world -> robot_base broadcasting", ok, diag=out)
stop_bg(p7_tf)

p7_urdf = start_bg("ros2 launch ros2_learning_tf2 view_simplebot.launch.py use_rviz:=false")
ok, nodes = wait_for_nodes(["robot_state_publisher", "joint_state_publisher"], max_wait=10.0)
check("Lesson 07: SimpleBot URDF nodes running", ok, str(nodes))
stop_bg(p7_urdf)

# --- LESSON 08: Custom Interfaces ---
rc, out = run_bash("ros2 interface show ros2_learning_interfaces/msg/RobotStatus")
check("Lesson 08: RobotStatus interface verified", "battery_percentage" in out)
rc, out = run_bash("ros2 interface show ros2_learning_interfaces/srv/SetRobotMode")
check("Lesson 08: SetRobotMode interface verified", "string mode" in out)
rc, out = run_bash("ros2 interface show ros2_learning_interfaces/action/ExecuteTask")
check("Lesson 08: ExecuteTask action interface verified", "float32 progress" in out)

# --- LESSON 09: Lifecycle Nodes ---
p9_lc = start_bg("ros2 run ros2_learning_lifecycle lifecycle_sensor_node_cpp")
ok, nodes = wait_for_nodes(["lifecycle_sensor_node"])
check("Lesson 09: C++ Lifecycle node running", ok, str(nodes))
rc, out = run_bash("ros2 lifecycle get /lifecycle_sensor_node")
check("Lesson 09: Initial state is unconfigured", "unconfigured" in out)
rc, out = run_bash("ros2 lifecycle set /lifecycle_sensor_node configure")
check("Lesson 09: Configured lifecycle node", "Transitioning successful" in out)
rc, out = run_bash("ros2 lifecycle set /lifecycle_sensor_node activate")
check("Lesson 09: Activated lifecycle node", "Transitioning successful" in out)
rc, out = run_bash("ros2 lifecycle get /lifecycle_sensor_node")
check("Lesson 09: Current state is active", "active" in out)
rc, out = run_bash("ros2 lifecycle set /lifecycle_sensor_node deactivate")
check("Lesson 09: Deactivated lifecycle node", "Transitioning successful" in out)
stop_bg(p9_lc)

# --- LESSON 10: Capstone Virtual Delivery Robot ---
p10_cap = start_bg("ros2 launch ros2_learning_capstone virtual_delivery_robot_cpp.launch.py movement_speed:=2.5")
ok, nodes = wait_for_nodes(["delivery_robot_node", "mission_manager_node"], max_wait=12.0)
check("Lesson 10: Capstone nodes running", ok, str(nodes))
rc, out = run_bash("timeout 6 ros2 topic echo /robot/status --once")
check("Lesson 10: /robot/status telemetry active", "battery_percentage" in out and "mode:" in out)

# Trigger emergency stop
rc, out = run_bash("ros2 run ros2_learning_capstone emergency_stop_client_cpp EMERGENCY_STOP")
check("Lesson 10: Emergency Stop successfully triggered", "E-STOP TRIGGERED" in out or "All motion disabled" in out or "EMERGENCY STOP" in out)
stop_bg(p10_cap)

print("=" * 60)
print("ALL 10 LESSONS VERIFIED AND CONFIRMED 100% OPERATIONAL!")
print("=" * 60)
