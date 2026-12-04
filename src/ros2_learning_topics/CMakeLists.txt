# Author: Rahul Ramasamy
# Email: rahul.r.joshua123@gmail.com
# GitHub: https://github.com/rahul-r-joshua
# Portfolio: https://rahul-r-joshua.github.io/portfolio/

cmake_minimum_required(VERSION 3.8)
project(ros2_learning_topics)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(ament_cmake_python REQUIRED)
find_package(rclcpp REQUIRED)
find_package(rclpy REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(std_msgs REQUIRED)

include_directories(include)

# C++ Executables
add_executable(simple_publisher_cpp src/simple_publisher.cpp)
ament_target_dependencies(simple_publisher_cpp rclcpp std_msgs)

add_executable(simple_subscriber_cpp src/simple_subscriber.cpp)
ament_target_dependencies(simple_subscriber_cpp rclcpp std_msgs)

add_executable(velocity_publisher_cpp src/velocity_publisher.cpp)
ament_target_dependencies(velocity_publisher_cpp rclcpp geometry_msgs)

add_executable(velocity_subscriber_cpp src/velocity_subscriber.cpp)
ament_target_dependencies(velocity_subscriber_cpp rclcpp geometry_msgs)

install(TARGETS
  simple_publisher_cpp
  simple_subscriber_cpp
  velocity_publisher_cpp
  velocity_subscriber_cpp
  DESTINATION lib/${PROJECT_NAME}
)

# Python Package
ament_python_install_package(${PROJECT_NAME})

# Python Executables
install(PROGRAMS
  ros2_learning_topics/simple_publisher.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME simple_publisher
)
install(PROGRAMS
  ros2_learning_topics/simple_publisher.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME simple_publisher_py
)
install(PROGRAMS
  ros2_learning_topics/simple_subscriber.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME simple_subscriber
)
install(PROGRAMS
  ros2_learning_topics/simple_subscriber.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME simple_subscriber_py
)
install(PROGRAMS
  ros2_learning_topics/velocity_publisher.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME velocity_publisher
)
install(PROGRAMS
  ros2_learning_topics/velocity_publisher.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME velocity_publisher_py
)
install(PROGRAMS
  ros2_learning_topics/velocity_subscriber.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME velocity_subscriber
)
install(PROGRAMS
  ros2_learning_topics/velocity_subscriber.py
  DESTINATION lib/${PROJECT_NAME}
  RENAME velocity_subscriber_py
)

# Optional / Challenge Solutions (built automatically if solutions/ files are present)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/solutions/cmd_vel_multiplexer.py")
  install(PROGRAMS
    solutions/cmd_vel_multiplexer.py
    DESTINATION lib/${PROJECT_NAME}
    RENAME cmd_vel_multiplexer
  )
  install(PROGRAMS
    solutions/cmd_vel_multiplexer.py
    DESTINATION lib/${PROJECT_NAME}
    RENAME cmd_vel_multiplexer_py
  )
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/solutions/velocity_filter_node.py")
  install(PROGRAMS
    solutions/velocity_filter_node.py
    DESTINATION lib/${PROJECT_NAME}
    RENAME velocity_filter_node
  )
  install(PROGRAMS
    solutions/velocity_filter_node.py
    DESTINATION lib/${PROJECT_NAME}
    RENAME velocity_filter_node_py
  )
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/solutions/cmd_vel_multiplexer.cpp")
  add_executable(cmd_vel_multiplexer_cpp solutions/cmd_vel_multiplexer.cpp)
  ament_target_dependencies(cmd_vel_multiplexer_cpp rclcpp geometry_msgs std_msgs)
  install(TARGETS cmd_vel_multiplexer_cpp DESTINATION lib/${PROJECT_NAME})
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/solutions/velocity_filter_node.cpp")
  add_executable(velocity_filter_node_cpp solutions/velocity_filter_node.cpp)
  ament_target_dependencies(velocity_filter_node_cpp rclcpp geometry_msgs)
  install(TARGETS velocity_filter_node_cpp DESTINATION lib/${PROJECT_NAME})
endif()

install(DIRECTORY include/
  DESTINATION include
)

ament_package()
