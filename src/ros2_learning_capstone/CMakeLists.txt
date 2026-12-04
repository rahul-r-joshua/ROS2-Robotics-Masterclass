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
