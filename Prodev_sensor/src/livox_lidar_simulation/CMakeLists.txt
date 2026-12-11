cmake_minimum_required(VERSION 3.8)
project(prodev_sensor)

find_package(ament_cmake REQUIRED)
find_package(ament_index_cpp REQUIRED)
find_package(gz_sim_vendor REQUIRED)
find_package(gz-sim8 REQUIRED)
find_package(gz_plugin_vendor REQUIRED)
find_package(gz-plugin2 REQUIRED COMPONENTS register)
find_package(gz_msgs_vendor REQUIRED)
find_package(gz-msgs10 REQUIRED)
find_package(gz_transport_vendor REQUIRED)
find_package(gz-transport13 REQUIRED)

add_library(prodev_mid360_system SHARED src/mid360_system.cpp)
target_compile_features(prodev_mid360_system PRIVATE cxx_std_17)
target_link_libraries(prodev_mid360_system PRIVATE ament_index_cpp::ament_index_cpp
  gz-sim8::gz-sim8 gz-plugin2::register gz-msgs10::core gz-transport13::core)
install(TARGETS prodev_mid360_system LIBRARY DESTINATION lib)

ament_environment_hooks(env-hooks/prodev_sensor.dsv.in)
install(DIRECTORY cad launch meshes rviz urdf worlds DESTINATION share/${PROJECT_NAME})
install(FILES scan_mode/mid360.csv scan_mode/LICENSE DESTINATION share/${PROJECT_NAME}/scan_mode)

if(BUILD_TESTING)
  find_package(ament_cmake_ros REQUIRED)
  find_package(launch_testing_ament_cmake REQUIRED)
  add_launch_test(test/test_mid360_demo.py TIMEOUT 200
    RUNNER "${ament_cmake_ros_DIR}/run_test_isolated.py")
endif()

ament_package()
