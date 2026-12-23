FROM ros@sha256:6513503d0b10e919fbe8134981d4f9d19b5c1f9b045b87a9fe3b0b9e03e7c2a9

# Mirror selection: official or ustc (University of Science and Technology of China)
ARG MIRROR=official
ARG DEBIAN_FRONTEND=noninteractive

# Set locale and timezone
ENV LANG=en_US.UTF-8
ENV LC_ALL=C.UTF-8
ENV TZ=Asia/Shanghai
RUN ln -snf /usr/share/zoneinfo/$TZ /etc/localtime && echo $TZ > /etc/timezone

# Switch to USTC mirror for apt and ROS2 packages when requested
RUN if [ "$MIRROR" = "ustc" ]; then \
        sed -i 's|http://archive.ubuntu.com/ubuntu/|http://mirrors.ustc.edu.cn/ubuntu/|g' /etc/apt/sources.list.d/ubuntu.sources && \
        sed -i 's|http://security.ubuntu.com/ubuntu/|http://mirrors.ustc.edu.cn/ubuntu/|g' /etc/apt/sources.list.d/ubuntu.sources && \
        sed -i 's|http://ports.ubuntu.com/ubuntu-ports|http://mirrors.ustc.edu.cn/ubuntu-ports|g' /etc/apt/sources.list.d/ubuntu.sources && \
        sed -i 's|http://packages.ros.org/ros2/ubuntu|http://mirrors.ustc.edu.cn/ros2/ubuntu|g' /etc/apt/sources.list.d/ros2.sources /usr/share/ros-apt-source/ros2.sources && \
        sed -i 's/^Types: deb deb-src/Types: deb/' /etc/apt/sources.list.d/ros2.sources /usr/share/ros-apt-source/ros2.sources; \
    fi

# Install essential build tools and remaining ROS2/Gazebo/SLAM dependencies
RUN apt-get update && apt-get install -y --no-install-recommends \
    git \
    build-essential \
    cmake \
    python3-pip \
    python3-colcon-common-extensions \
    python3-vcstool \
    python3-colcon-mixin \
    wget \
    vim \
    bash-completion \
    ros-jazzy-desktop \
    ros-jazzy-ros-gz \
    ros-jazzy-gz-ros2-control \
    ros-jazzy-controller-manager \
    ros-jazzy-joint-state-broadcaster \
    ros-jazzy-joint-trajectory-controller \
    ros-jazzy-ros2controlcli \
    ros-jazzy-robot-state-publisher \
    ros-jazzy-joint-state-publisher \
    ros-jazzy-joint-state-publisher-gui \
    ros-jazzy-effort-controllers \
    ros-jazzy-xacro \
    ros-jazzy-tf2-ros \
    ros-jazzy-tf2-tools \
    ros-jazzy-rviz2 \
    ros-jazzy-cartographer-ros \
    ros-jazzy-cartographer-rviz \
    ros-jazzy-ament-* \
    && rm -rf /var/lib/apt/lists/*

# Desktop control panel and its Chinese labels
RUN apt-get update && apt-get install -y --no-install-recommends \
    qtbase5-dev \
    libqt5svg5-dev \
    fonts-noto-cjk \
    && rm -rf /var/lib/apt/lists/*

# Create workspace
ENV ROS_WS=/ros2_ws
RUN mkdir -p ${ROS_WS}/src
WORKDIR ${ROS_WS}

# Copy source packages
COPY Prodev_bringup/ ${ROS_WS}/src/Prodev_bringup/
COPY Prodev_slam/ ${ROS_WS}/src/Prodev_slam/
COPY Prodev_control_ui/ ${ROS_WS}/src/Prodev_control_ui/
COPY Prodev_sensor/src/livox_lidar_simulation/ ${ROS_WS}/src/Prodev_sensor/src/livox_lidar_simulation/
COPY Prodev_sensor/src/prodev_camera/ ${ROS_WS}/src/Prodev_sensor/src/prodev_camera/
COPY Prodev_model/ ${ROS_WS}/src/Prodev_model/
COPY Prodev_control/ ${ROS_WS}/src/Prodev_control/

# Build the workspace
RUN /bin/bash -c "source /opt/ros/jazzy/setup.bash && colcon build --symlink-install"

# Create entrypoint script
RUN echo '#!/bin/bash\n\
set -e\n\
\n\
# Source ROS2\n\
source /opt/ros/jazzy/setup.bash\n\
\n\
# Source workspace if built\n\
if [ -f ${ROS_WS}/install/setup.bash ]; then\n\
    source ${ROS_WS}/install/setup.bash\n\
fi\n\
\n\
exec "$@"' > /ros2_entrypoint.sh \
    && chmod +x /ros2_entrypoint.sh

ENTRYPOINT ["/ros2_entrypoint.sh"]
CMD ["bash"]
