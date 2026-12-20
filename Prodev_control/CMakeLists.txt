cmake_minimum_required(VERSION 3.8)
project(prodev_control LANGUAGES CXX)

if(NOT CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 17)
endif()
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(nav_msgs REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(std_msgs REQUIRED)
find_package(trajectory_msgs REQUIRED)
find_package(ros_gz_interfaces REQUIRED)

add_library(balance_core
  src/estimator/state_estimator.cpp
  src/controller/balance_controller.cpp
  src/kinematics/leg_kinematics.cpp
)
target_include_directories(balance_core
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)
target_compile_options(balance_core PRIVATE -Wall -Wextra -Wpedantic)

add_executable(balance_controller_node src/nodes/balance_controller_node.cpp)
target_link_libraries(balance_controller_node balance_core)
ament_target_dependencies(balance_controller_node
  rclcpp
  geometry_msgs
  nav_msgs
  sensor_msgs
  std_msgs
  trajectory_msgs
  ros_gz_interfaces
)
target_compile_options(balance_controller_node PRIVATE -Wall -Wextra -Wpedantic)

install(
  TARGETS balance_core balance_controller_node
  EXPORT export_balance_core
  ARCHIVE DESTINATION lib
  LIBRARY DESTINATION lib
  RUNTIME DESTINATION lib/${PROJECT_NAME}
)
install(DIRECTORY include/ DESTINATION include)
install(DIRECTORY config doc launch worlds DESTINATION share/${PROJECT_NAME})
install(FILES readme.md DESTINATION share/${PROJECT_NAME})

ament_export_targets(export_balance_core HAS_LIBRARY_TARGET)
ament_export_include_directories(include)
ament_export_dependencies(rclcpp geometry_msgs nav_msgs sensor_msgs std_msgs trajectory_msgs ros_gz_interfaces)

if(BUILD_TESTING)
  find_package(ament_cmake_gtest REQUIRED)

  ament_add_gtest(balance_core_test
    test/balance_core_test.cpp
  )
  if(TARGET balance_core_test)
    target_link_libraries(balance_core_test balance_core)
  endif()
endif()

ament_package()
