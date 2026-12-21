# Tools

> **English | [简体中文](readme_CN.md) | [Project README](../README.md)**

This directory stores project helper tools and scripts.

## Available Tools

### Docker

- `scripts/docker_run.sh` — Quickly start the Docker container. See the [script guide](../scripts/readme.md).

### SLAM

#### Save a Map

~~~bash
# Freeze the Cartographer trajectory
ros2 service call /finish_trajectory cartographer_ros_msgs/srv/FinishTrajectory "{trajectory_id: 0}"

# Save in pbstream format
ros2 service call /write_state cartographer_ros_msgs/srv/WriteState "{filename: '/ros2_ws/map.pbstream'}"

# Copy from the container to the host
docker cp prodev_jazzy_container:/ros2_ws/map.pbstream ~/map.pbstream
~~~

#### Keyboard Control

~~~bash
ros2 run teleop_twist_keyboard teleop_twist_keyboard
~~~

#### TF Debugging

~~~bash
# View the TF tree
ros2 run tf2_tools view_frames

# Listen to the transform between two frames
ros2 run tf2_ros tf2_echo odom base_link

# List topics
ros2 topic list

# Check topic frequencies
ros2 topic hz /scan
ros2 topic hz /odom
~~~

#### Node Diagnostics

~~~bash
# List running nodes
ros2 node list

# Show node information
ros2 node info /cartographer_node

# View logs
ros2 topic echo /rosout --field name --field msg 2>&1 | grep -i cartographer
~~~

### Build Tools

~~~bash
# Build with colcon
source /opt/ros/jazzy/setup.bash
colcon build --symlink-install

# Build one package
colcon build --packages-select Prodev_slam
~~~
