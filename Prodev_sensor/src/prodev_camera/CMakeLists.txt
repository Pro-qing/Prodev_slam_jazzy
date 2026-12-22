cmake_minimum_required(VERSION 3.8)
project(prodev_camera)

find_package(ament_cmake REQUIRED)

ament_environment_hooks(env-hooks/prodev_camera.dsv.in)
install(DIRECTORY cad launch meshes rviz urdf worlds DESTINATION share/${PROJECT_NAME})
install(PROGRAMS scripts/depth_colorizer.py DESTINATION lib/${PROJECT_NAME})

if(BUILD_TESTING)
  find_package(ament_cmake_ros REQUIRED)
  find_package(launch_testing_ament_cmake REQUIRED)
  add_launch_test(test/test_d455_demo.py TIMEOUT 150
    RUNNER "${ament_cmake_ros_DIR}/run_test_isolated.py")
endif()

ament_package()
