# Author: Rahul Ramasamy
# Email: rahul.r.joshua123@gmail.com
# GitHub: https://github.com/rahul-r-joshua
# Portfolio: https://rahul-r-joshua.github.io/portfolio/

cmake_minimum_required(VERSION 3.8)
project(ros2_learning_launch)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(ament_cmake_python REQUIRED)
find_package(rclcpp REQUIRED)
find_package(rclpy REQUIRED)
find_package(std_msgs REQUIRED)

include_directories(include)

# Install Python package module
ament_python_install_package(${PROJECT_NAME})

# Install Python executables
install(PROGRAMS
  ${PROJECT_NAME}/sensor_publisher.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME sensor_publisher
)
install(PROGRAMS
  ${PROJECT_NAME}/sensor_publisher.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME sensor_publisher_py
)

install(PROGRAMS
  ${PROJECT_NAME}/data_processor.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME data_processor
)
install(PROGRAMS
  ${PROJECT_NAME}/data_processor.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME data_processor_py
)

install(PROGRAMS
  ${PROJECT_NAME}/system_monitor.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME system_monitor
)
install(PROGRAMS
  ${PROJECT_NAME}/system_monitor.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME system_monitor_py
)

# C++ Executables
add_executable(sensor_publisher_cpp src/sensor_publisher.cpp)
ament_target_dependencies(sensor_publisher_cpp
  rclcpp
  std_msgs
)

add_executable(data_processor_cpp src/data_processor.cpp)
ament_target_dependencies(data_processor_cpp
  rclcpp
  std_msgs
)

add_executable(system_monitor_cpp src/system_monitor.cpp)
ament_target_dependencies(system_monitor_cpp
  rclcpp
  std_msgs
)

# Install C++ executables
install(TARGETS
  sensor_publisher_cpp
  data_processor_cpp
  system_monitor_cpp
  DESTINATION lib/${PROJECT_NAME}
)

install(DIRECTORY include/
  DESTINATION include
)

# Install launch and solutions directories
install(DIRECTORY
  launch
  solutions
  DESTINATION share/${PROJECT_NAME}
)

ament_package()
