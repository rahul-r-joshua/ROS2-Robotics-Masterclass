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
