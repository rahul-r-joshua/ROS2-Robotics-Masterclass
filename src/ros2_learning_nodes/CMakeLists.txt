# Author: Rahul Ramasamy
# Email: rahul.r.joshua123@gmail.com
# GitHub: https://github.com/rahul-r-joshua
# Portfolio: https://rahul-r-joshua.github.io/portfolio/

cmake_minimum_required(VERSION 3.8)
project(ros2_learning_nodes)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(ament_cmake_python REQUIRED)
find_package(rclcpp REQUIRED)
find_package(rclpy REQUIRED)
find_package(std_msgs REQUIRED)

include_directories(include)

# C++ Library
add_library(nodes_lib
  src/hello_node.cpp
)
ament_target_dependencies(nodes_lib rclcpp)

# C++ Executables
add_executable(hello_node_cpp src/hello_node_main.cpp)
target_link_libraries(hello_node_cpp nodes_lib)
ament_target_dependencies(hello_node_cpp rclcpp)

add_executable(companion_node_cpp src/companion_node.cpp)
ament_target_dependencies(companion_node_cpp rclcpp)

add_executable(talker_node_cpp src/talker_node.cpp src/talker_node_main.cpp)
ament_target_dependencies(talker_node_cpp rclcpp std_msgs)

add_executable(listener_node_cpp src/listener_node.cpp src/listener_node_main.cpp)
ament_target_dependencies(listener_node_cpp rclcpp std_msgs)

install(TARGETS
  nodes_lib
  hello_node_cpp
  companion_node_cpp
  talker_node_cpp
  listener_node_cpp
  DESTINATION lib/${PROJECT_NAME}
)

install(DIRECTORY include/
  DESTINATION include
)

# Python Package installation
ament_python_install_package(${PROJECT_NAME})

# Python Executables
install(PROGRAMS
  ros2_learning_nodes/hello_node.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME hello_node
)
install(PROGRAMS
  ros2_learning_nodes/hello_node.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME hello_node_py
)
install(PROGRAMS
  ros2_learning_nodes/companion_node.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME companion_node
)
install(PROGRAMS
  ros2_learning_nodes/companion_node.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME companion_node_py
)

# Optional / Challenge Solutions (built automatically if solutions/ files are present)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/solutions/second_node.py")
  install(PROGRAMS
    solutions/second_node.py
    DESTINATION lib/${PROJECT_NAME}
    RENAME second_node
  )
  install(PROGRAMS
    solutions/second_node.py
    DESTINATION lib/${PROJECT_NAME}
    RENAME second_node_py
  )
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/solutions/second_node_cpp.cpp")
  add_executable(second_node_cpp solutions/second_node_cpp.cpp)
  ament_target_dependencies(second_node_cpp rclcpp)
  install(TARGETS second_node_cpp DESTINATION lib/${PROJECT_NAME})
endif()

ament_package()
