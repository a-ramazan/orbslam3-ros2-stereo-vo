#!/usr/bin/env bash
set -euo pipefail

source /opt/ros/humble/setup.bash

if [ -f /workspace/orbslam3_ros2_ws/install/setup.bash ]; then
  source /workspace/orbslam3_ros2_ws/install/setup.bash
fi

exec "$@"
