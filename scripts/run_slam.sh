#!/usr/bin/env bash
set -euo pipefail

WORKSPACE="${WORKSPACE:-/workspace}"
ROS_WS="${ROS_WS:-$WORKSPACE/orbslam3_ros2_ws}"
DATASET_DIR="${DATASET_DIR:-$WORKSPACE/kitti_00}"
VOC_FILE="${VOC_FILE:-$ROS_WS/src/ros2_orb_slam3/orb_slam3/Vocabulary/ORBvoc.txt.bin}"
SETTINGS_FILE="${SETTINGS_FILE:-$WORKSPACE/kitti.yaml}"
USE_VIEWER="${USE_VIEWER:-false}"

source /opt/ros/humble/setup.bash

if [ ! -f "$ROS_WS/install/setup.bash" ]; then
  echo "Workspace is not built yet: $ROS_WS/install/setup.bash not found" >&2
  echo "Run 'colcon build --symlink-install' inside $ROS_WS first." >&2
  exit 1
fi

source "$ROS_WS/install/setup.bash"

for required_path in \
  "$VOC_FILE" \
  "$SETTINGS_FILE" \
  "$DATASET_DIR/image_2" \
  "$DATASET_DIR/image_3" \
  "$DATASET_DIR/times.txt"; do
  if [ ! -e "$required_path" ]; then
    echo "Missing required path: $required_path" >&2
    exit 1
  fi
done

cd "$ROS_WS"

exec ros2 run ros2_orb_slam3 stereo_node_cpp --ros-args \
  -p voc_file:="$VOC_FILE" \
  -p settings_file:="$SETTINGS_FILE" \
  -p use_viewer:="$USE_VIEWER" \
  -p use_dataset:=true \
  -p dataset_left_dir:="$DATASET_DIR/image_2" \
  -p dataset_right_dir:="$DATASET_DIR/image_3" \
  -p dataset_timestamps:="$DATASET_DIR/times.txt"
