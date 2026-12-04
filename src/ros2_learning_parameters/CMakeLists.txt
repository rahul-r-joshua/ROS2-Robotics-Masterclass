# Author: Rahul Ramasamy
# Email: rahul.r.joshua123@gmail.com
# GitHub: https://github.com/rahul-r-joshua
# Portfolio: https://rahul-r-joshua.github.io/portfolio/

cmake_minimum_required(VERSION 3.8)
project(ros2_learning_parameters)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(ament_cmake_python REQUIRED)
find_package(rclcpp REQUIRED)
find_package(rclpy REQUIRED)
find_package(rcl_interfaces REQUIRED)

include_directories(include)

# Install Python package module
ament_python_install_package(${PROJECT_NAME})

# Install Python executables
install(PROGRAMS
  ${PROJECT_NAME}/configurable_robot_node.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME configurable_robot_node
)
install(PROGRAMS
  ${PROJECT_NAME}/configurable_robot_node.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME configurable_robot_node_py
)

# Optional / Challenge Python executables (built automatically if solutions/ files are present)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/solutions/strict_limits_node.py")
  install(PROGRAMS
    solutions/strict_limits_node.py
    DESTINATION lib/${PROJECT_NAME}
    RENAME strict_limits_node
  )
  install(PROGRAMS
    solutions/strict_limits_node.py
    DESTINATION lib/${PROJECT_NAME}
    RENAME strict_limits_node_py
  )
endif()

# C++ Executables
add_executable(configurable_robot_node_cpp src/configurable_robot_node.cpp)
ament_target_dependencies(configurable_robot_node_cpp
  rclcpp
  rcl_interfaces
)

# Install core C++ executables
install(TARGETS
  configurable_robot_node_cpp
  DESTINATION lib/${PROJECT_NAME}
)

# Optional / Challenge C++ executable
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/solutions/strict_limits_node.cpp")
  add_executable(strict_limits_node_cpp solutions/strict_limits_node.cpp)
  ament_target_dependencies(strict_limits_node_cpp
    rclcpp
    rcl_interfaces
  )
  install(TARGETS
    strict_limits_node_cpp
    DESTINATION lib/${PROJECT_NAME}
  )
endif()

install(DIRECTORY include/
  DESTINATION include
)

# Install config and launch directories
install(DIRECTORY
  config
  launch
  DESTINATION share/${PROJECT_NAME}
)

ament_package()
