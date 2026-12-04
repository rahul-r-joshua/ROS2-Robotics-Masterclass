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
