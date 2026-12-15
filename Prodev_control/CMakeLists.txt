cmake_minimum_required(VERSION 3.8)
project(prodev_control LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(ament_cmake REQUIRED)

install(FILES readme.md DESTINATION share/${PROJECT_NAME})
install(DIRECTORY doc DESTINATION share/${PROJECT_NAME} PATTERN ".gitkeep" EXCLUDE)

ament_package()
