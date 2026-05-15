cmake_minimum_required(VERSION 3.10)
project(hybrid_a_star_zm0612)

message(STATUS "Hybrid A star - ROS 2 Port")
message(STATUS "Author: Zhang Zhimeng")

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -O3")
set(CMAKE_BUILD_TYPE "Release")

list(APPEND CMAKE_MODULE_PATH ${CMAKE_CURRENT_SOURCE_DIR}/cmake)

find_package(Eigen3 REQUIRED)
find_package(OpenCV REQUIRED)
include(cmake/glog.cmake)

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(nav_msgs REQUIRED)
find_package(visualization_msgs REQUIRED)
find_package(tf2 REQUIRED)
find_package(tf2_ros REQUIRED)
find_package(tf2_geometry_msgs REQUIRED)

add_library(PATH_SEARCHER_LIB SHARED
    src/rs_path.cpp
    src/costmap_subscriber.cpp
    src/goal_pose_subscriber.cpp
    src/init_pose_subscriber.cpp
    src/hybrid_a_star.cpp
    src/hybrid_a_star_flow.cpp
    src/dubins.cpp
    src/dynamicvoronoi.cpp
    src/bucketedqueue.cpp
    src/smoother.cpp
)

target_include_directories(PATH_SEARCHER_LIB PUBLIC
    include
    ${EIGEN3_INCLUDE_DIRS}
    ${GLOG_INCLUDE_DIRS}
    ${OpenCV_INCLUDE_DIRS}
)

ament_target_dependencies(PATH_SEARCHER_LIB
    rclcpp
    nav_msgs
    visualization_msgs
    tf2
    tf2_ros
    tf2_geometry_msgs
)

target_link_libraries(PATH_SEARCHER_LIB
    ${OpenCV_LIBS}
    ${GLOG_LIBRARIES}
)

add_executable(hybrid_a_star_zm0612 app/hybrid_a_star_zm0612.cpp)

target_include_directories(hybrid_a_star_zm0612 PRIVATE
    ${GLOG_INCLUDE_DIRS}
)

ament_target_dependencies(hybrid_a_star_zm0612
    rclcpp
)

target_link_libraries(hybrid_a_star_zm0612
    PATH_SEARCHER_LIB
)

install(TARGETS PATH_SEARCHER_LIB
    ARCHIVE DESTINATION lib
    LIBRARY DESTINATION lib
)

install(TARGETS hybrid_a_star_zm0612
    RUNTIME DESTINATION lib/${PROJECT_NAME}
)

install(PROGRAMS scripts/map_publisher.py
    DESTINATION lib/${PROJECT_NAME}
)

install(DIRECTORY
    launch
    maps
    rviz
    model
    DESTINATION share/${PROJECT_NAME}
)

ament_package()
