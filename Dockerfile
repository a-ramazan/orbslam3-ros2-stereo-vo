FROM nvidia/cuda:12.1.0-devel-ubuntu22.04

ENV DEBIAN_FRONTEND=noninteractive

# Base build and system tools
RUN apt-get update && apt-get install -y \
    curl \
    gnupg \
    lsb-release \
    build-essential \
    cmake \
    git \
    wget \
    software-properties-common \
    && rm -rf /var/lib/apt/lists/*

# ROS 2 Humble repository
RUN curl -fsSL https://raw.githubusercontent.com/ros/rosdistro/master/ros.key \
    | gpg --dearmor -o /usr/share/keyrings/ros-archive-keyring.gpg
RUN echo "deb [arch=$(dpkg --print-architecture) signed-by=/usr/share/keyrings/ros-archive-keyring.gpg] http://packages.ros.org/ros2/ubuntu jammy main" \
    > /etc/apt/sources.list.d/ros2.list

# ROS 2 runtime and build dependencies
RUN apt-get update && apt-get install -y \
    ros-humble-desktop \
    python3-rosdep \
    python3-colcon-common-extensions \
    ros-humble-cv-bridge \
    ros-humble-image-transport \
    ros-humble-message-filters \
    ros-humble-sensor-msgs \
    ros-humble-nav-msgs \
    ros-humble-tf2 \
    ros-humble-tf2-ros \
    ros-humble-rclcpp \
    ros-humble-rclpy \
    ros-humble-std-msgs \
    && rm -rf /var/lib/apt/lists/*

# Native libraries required by ORB-SLAM3
RUN apt-get update && apt-get install -y \
    libeigen3-dev \
    libopencv-dev \
    libboost-all-dev \
    libssl-dev \
    libglew-dev \
    python3-pip \
    && rm -rf /var/lib/apt/lists/*

# Pangolin build dependencies
RUN apt-get update && apt-get install -y \
    libgl1-mesa-dev \
    libwayland-dev \
    libxkbcommon-dev \
    wayland-protocols \
    libegl1-mesa-dev \
    libglvnd-dev \
    libglfw3-dev \
    && rm -rf /var/lib/apt/lists/*

RUN cd /tmp && \
    git clone --depth 1 --branch v0.8 https://github.com/stevenlovegrove/Pangolin.git && \
    cd Pangolin && \
    mkdir build && cd build && \
    cmake .. -DBUILD_PANGOLIN_VIDEO=OFF -DBUILD_PANGOLIN_PYTHON=OFF && \
    make -j"$(nproc)" && \
    make install && \
    rm -rf /tmp/Pangolin

# Python utilities for evaluation
RUN pip3 install numpy opencv-python matplotlib evo

# Shell environment
RUN echo "source /opt/ros/humble/setup.bash" >> /root/.bashrc

WORKDIR /workspace
