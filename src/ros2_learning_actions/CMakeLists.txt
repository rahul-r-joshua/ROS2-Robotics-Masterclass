# Author: Rahul Ramasamy
# Email: rahul.r.joshua123@gmail.com
# GitHub: https://github.com/rahul-r-joshua
# Portfolio: https://rahul-r-joshua.github.io/portfolio/

cmake_minimum_required(VERSION 3.8)
project(ros2_learning_actions)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(ament_cmake_python REQUIRED)
find_package(rclcpp REQUIRED)
find_package(rclcpp_action REQUIRED)
find_package(rclpy REQUIRED)
find_package(ros2_learning_interfaces REQUIRED)

include_directories(include)

# Install Python package module
ament_python_install_package(${PROJECT_NAME})

# Install Python executables
install(PROGRAMS
  ${PROJECT_NAME}/move_distance_action_server.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME move_distance_action_server
)
install(PROGRAMS
  ${PROJECT_NAME}/move_distance_action_server.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME move_distance_action_server_py
)
install(PROGRAMS
  ${PROJECT_NAME}/move_distance_action_client.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME move_distance_action_client
)
install(PROGRAMS
  ${PROJECT_NAME}/move_distance_action_client.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME move_distance_action_client_py
)

# C++ Executables
add_executable(move_distance_action_server_cpp src/move_distance_action_server.cpp)
ament_target_dependencies(move_distance_action_server_cpp
  rclcpp
  rclcpp_action
  ros2_learning_interfaces
)

add_executable(move_distance_action_client_cpp src/move_distance_action_client.cpp)
ament_target_dependencies(move_distance_action_client_cpp
  rclcpp
  rclcpp_action
  ros2_learning_interfaces
)

# Install C++ executables
install(TARGETS
  move_distance_action_server_cpp
  move_distance_action_client_cpp
  DESTINATION lib/${PROJECT_NAME}
)

install(DIRECTORY include/
  DESTINATION include
)

# Optional / Challenge Solutions (built automatically if solutions/ files are present)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/solutions/cancel_client.py")
  install(PROGRAMS
    solutions/cancel_client.py
    DESTINATION lib/${PROJECT_NAME}
    RENAME cancel_client
  )
  install(PROGRAMS
    solutions/cancel_client.py
    DESTINATION lib/${PROJECT_NAME}
    RENAME cancel_client_py
  )
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/solutions/cancel_client.cpp")
  add_executable(cancel_client_cpp solutions/cancel_client.cpp)
  ament_target_dependencies(cancel_client_cpp
    rclcpp
    rclcpp_action
    ros2_learning_interfaces
  )
  install(TARGETS cancel_client_cpp DESTINATION lib/${PROJECT_NAME})
endif()

ament_package()
