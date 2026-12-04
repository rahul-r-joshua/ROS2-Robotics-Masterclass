# Author: Rahul Ramasamy
# Email: rahul.r.joshua123@gmail.com
# GitHub: https://github.com/rahul-r-joshua
# Portfolio: https://rahul-r-joshua.github.io/portfolio/

cmake_minimum_required(VERSION 3.8)
project(ros2_learning_tf2)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(ament_cmake_python REQUIRED)
find_package(rclcpp REQUIRED)
find_package(rclpy REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(tf2 REQUIRED)
find_package(tf2_ros REQUIRED)
find_package(tf2_geometry_msgs REQUIRED)

include_directories(include)

# Install Python package module
ament_python_install_package(${PROJECT_NAME})

# Install Python executables
install(PROGRAMS
  ${PROJECT_NAME}/static_frame_broadcaster.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME static_frame_broadcaster
)
install(PROGRAMS
  ${PROJECT_NAME}/static_frame_broadcaster.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME static_frame_broadcaster_py
)

install(PROGRAMS
  ${PROJECT_NAME}/dynamic_frame_broadcaster.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME dynamic_frame_broadcaster
)
install(PROGRAMS
  ${PROJECT_NAME}/dynamic_frame_broadcaster.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME dynamic_frame_broadcaster_py
)

install(PROGRAMS
  ${PROJECT_NAME}/sensor_coordinate_listener.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME sensor_coordinate_listener
)
install(PROGRAMS
  ${PROJECT_NAME}/sensor_coordinate_listener.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME sensor_coordinate_listener_py
)

# Optional / Challenge Solutions (built automatically if solutions/ files are present)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/solutions/camera_frame_broadcaster.py")
  install(PROGRAMS
    solutions/camera_frame_broadcaster.py
    DESTINATION lib/${PROJECT_NAME}
    RENAME camera_frame_broadcaster
  )
  install(PROGRAMS
    solutions/camera_frame_broadcaster.py
    DESTINATION lib/${PROJECT_NAME}
    RENAME camera_frame_broadcaster_py
  )
endif()

# C++ Executables
add_executable(static_frame_broadcaster_cpp src/static_frame_broadcaster.cpp)
ament_target_dependencies(static_frame_broadcaster_cpp
  rclcpp
  geometry_msgs
  tf2
  tf2_ros
)

add_executable(dynamic_frame_broadcaster_cpp src/dynamic_frame_broadcaster.cpp)
ament_target_dependencies(dynamic_frame_broadcaster_cpp
  rclcpp
  geometry_msgs
  tf2
  tf2_ros
)

add_executable(sensor_coordinate_listener_cpp src/sensor_coordinate_listener.cpp)
ament_target_dependencies(sensor_coordinate_listener_cpp
  rclcpp
  geometry_msgs
  tf2
  tf2_ros
  tf2_geometry_msgs
)

# Install core C++ executables
install(TARGETS
  static_frame_broadcaster_cpp
  dynamic_frame_broadcaster_cpp
  sensor_coordinate_listener_cpp
  DESTINATION lib/${PROJECT_NAME}
)

# Optional / Challenge C++ Executable
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/solutions/camera_frame_broadcaster.cpp")
  add_executable(camera_frame_broadcaster_cpp solutions/camera_frame_broadcaster.cpp)
  ament_target_dependencies(camera_frame_broadcaster_cpp
    rclcpp
    geometry_msgs
    tf2
    tf2_ros
  )
  install(TARGETS
    camera_frame_broadcaster_cpp
    DESTINATION lib/${PROJECT_NAME}
  )
endif()

# Install asset directories
install(DIRECTORY
  launch
  urdf
  rviz
  solutions
  DESTINATION share/${PROJECT_NAME}
)

install(DIRECTORY include/
  DESTINATION include
)

ament_package()
