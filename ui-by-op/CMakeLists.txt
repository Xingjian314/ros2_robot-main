cmake_minimum_required(VERSION 3.5)
project(ui_qt6_ros2)

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(cv_bridge REQUIRED)
find_package(OpenCV REQUIRED)
find_package(Qt6 REQUIRED COMPONENTS Widgets)

set(CMAKE_AUTOMOC ON)

add_executable(ui_qt6_ros2
  src/main.cpp
  src/main_window.cpp
  src/ros_node.cpp
)

target_include_directories(ui_qt6_ros2 PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(ui_qt6_ros2
  Qt6::Widgets
  ${cv_bridge_LIBRARIES}
  ${OpenCV_LIBRARIES}
)

ament_target_dependencies(ui_qt6_ros2
  rclcpp
  sensor_msgs
  geometry_msgs
  cv_bridge
)

install(TARGETS ui_qt6_ros2
  DESTINATION lib/${PROJECT_NAME}
)

install(DIRECTORY launch
  DESTINATION share/${PROJECT_NAME}
)

ament_package()
