# Author: Rahul Ramasamy
# Email: rahul.r.joshua123@gmail.com
# GitHub: https://github.com/rahul-r-joshua
# Portfolio: https://rahul-r-joshua.github.io/portfolio/

cmake_minimum_required(VERSION 3.8)
project(ros2_learning_interfaces)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(rosidl_default_generators REQUIRED)
find_package(action_msgs REQUIRED)

rosidl_generate_interfaces(${PROJECT_NAME}
  "msg/RobotStatus.msg"
  "srv/SetRobotMode.srv"
  "action/ExecuteTask.action"
  "action/MoveDistance.action"
  DEPENDENCIES action_msgs
)

# Optional / Challenge Solutions
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/solutions/battery_guard_node.py")
  install(PROGRAMS
    solutions/battery_guard_node.py
    DESTINATION lib/${PROJECT_NAME}
    RENAME battery_guard_node
  )
  install(PROGRAMS
    solutions/battery_guard_node.py
    DESTINATION lib/${PROJECT_NAME}
    RENAME battery_guard_node_py
  )
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/solutions/battery_guard_node.cpp")
  find_package(rclcpp REQUIRED)
  add_executable(battery_guard_node_cpp solutions/battery_guard_node.cpp)
  rosidl_target_interfaces(battery_guard_node_cpp ${PROJECT_NAME} "rosidl_typesupport_cpp")
  target_include_directories(battery_guard_node_cpp PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
  )
  ament_target_dependencies(battery_guard_node_cpp rclcpp)
  install(TARGETS battery_guard_node_cpp DESTINATION lib/${PROJECT_NAME})
  install(DIRECTORY include/ DESTINATION include)
endif()

ament_package()
