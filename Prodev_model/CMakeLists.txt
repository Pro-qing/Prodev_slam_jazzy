cmake_minimum_required(VERSION 3.8)
project(prodev_model)
find_package(ament_cmake REQUIRED)

install(DIRECTORY
  config
  urdf
  launch
  rviz
  DESTINATION share/${PROJECT_NAME}
)

ament_package()
