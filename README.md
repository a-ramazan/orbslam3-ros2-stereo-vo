# Stereo Visual Odometry with ORB-SLAM3 and ROS 2

Containerized ROS 2 Humble workspace for running stereo visual odometry with ORB-SLAM3 on KITTI-style datasets. The repository packages the upstream `ros2_orb_slam3` source tree inside a reproducible Docker workflow, adds dataset-driven launch scripts, and includes evaluation utilities for trajectory accuracy analysis.

![Stereo visual odometry demo](output.gif)

## Overview

This project is designed for running ORB-SLAM3 in stereo mode against offline image sequences. The current workflow targets KITTI Odometry sequence layouts:

- `image_2/` for rectified left images
- `image_3/` for rectified right images
- `times.txt` for frame timestamps
- `gt_tum.txt` for optional trajectory evaluation with `evo`

The repository keeps the ROS 2 package source under `orbslam3_ros2_ws/src/ros2_orb_slam3` and provides a thin repository layer around it for:

- Docker-based environment setup on Ubuntu 22.04 / ROS 2 Humble
- A single entrypoint for stereo dataset playback
- Trajectory evaluation and comparison scripts
- GitHub-friendly repository hygiene

## Features

- ORB-SLAM3 stereo execution through ROS 2 Humble
- Docker image with CUDA base, Pangolin, OpenCV, Eigen, Boost, and `evo`
- KITTI stereo camera configuration included in `kitti.yaml`
- Evaluation script for ATE/RPE report generation
- Comparison script for studying error growth across multiple frame budgets
- Embedded demo GIF directly renderable on GitHub

## Repository Layout

```text
.
|-- Dockerfile
|-- docker-compose.yaml
|-- entrypoint.sh
|-- kitti.yaml
|-- output.gif
|-- scripts/
|   `-- run_slam.sh
|-- kitti_00/                      # dataset location (not versioned)
`-- orbslam3_ros2_ws/
    |-- compare.py
    |-- evaluate.py
    `-- src/ros2_orb_slam3/        # ROS 2 ORB-SLAM3 package sources
```

## Requirements

- Docker with Compose support
- NVIDIA Container Toolkit if GPU acceleration is required
- X server forwarding if you want to enable the Pangolin viewer
- A KITTI-style stereo sequence placed in `kitti_00/`

The dataset itself is intentionally not committed. The expected structure is:

```text
kitti_00/
|-- image_2/
|-- image_3/
|-- times.txt
`-- gt_tum.txt                     # optional, required only for evaluation
```

## Quick Start

### 1. Build the container

```bash
docker compose build
```

### 2. Open a shell inside the prepared environment

```bash
docker compose run --rm slam
```

### 3. Build the ROS 2 workspace

```bash
cd /workspace/orbslam3_ros2_ws
colcon build --symlink-install
```

### 4. Run stereo visual odometry on the dataset

```bash
bash /workspace/scripts/run_slam.sh
```

By default the launcher uses:

- dataset directory: `/workspace/kitti_00`
- settings file: `/workspace/kitti.yaml`
- vocabulary file: `/workspace/orbslam3_ros2_ws/src/ros2_orb_slam3/orb_slam3/Vocabulary/ORBvoc.txt.bin`

You can override any of them through environment variables:

```bash
DATASET_DIR=/workspace/kitti_00 \
SETTINGS_FILE=/workspace/kitti.yaml \
USE_VIEWER=false \
bash /workspace/scripts/run_slam.sh
```

Generated trajectories are written to:

- `/workspace/orbslam3_ros2_ws/trajectory_tum.txt`
- `/workspace/orbslam3_ros2_ws/keyframe_trajectory.txt`

## Evaluation

If `gt_tum.txt` is available in the dataset directory, run:

```bash
python3 /workspace/orbslam3_ros2_ws/evaluate.py --dataset-dir /workspace/kitti_00
```

This creates `ATE` and `RPE` reports under:

```text
/workspace/kitti_00/evaluation/
```

## Multi-Frame Comparison

To measure how trajectory quality changes with longer prefixes of the sequence:

```bash
python3 /workspace/orbslam3_ros2_ws/compare.py \
  --dataset-dir /workspace/kitti_00 \
  --settings-file /workspace/kitti.yaml
```

This script:

1. runs stereo ORB-SLAM3 on the full sequence,
2. slices the resulting trajectory at multiple frame counts,
3. computes ATE/RPE using `evo`,
4. saves a combined PDF plot.

## Notes on Repository Packaging

- Large local artifacts such as extracted datasets, build products, and duplicate 145 MB vocabulary files are excluded through `.gitignore`.
- The runtime uses `ORBvoc.txt.bin` from the embedded ORB-SLAM3 vocabulary directory to stay within GitHub file size limits.
- The original upstream package metadata was preserved, while the nested Git metadata was isolated so the workspace can be versioned as a single repository.

## Attribution

The core SLAM implementation is based on ORB-SLAM3 and the `ros2_orb_slam3` ROS 2 wrapper included in `orbslam3_ros2_ws/src/ros2_orb_slam3`.

- ORB-SLAM3: [UZ-SLAMLab/ORB_SLAM3](https://github.com/UZ-SLAMLab/ORB_SLAM3)
- ROS 2 wrapper source bundled in this repository retains its original GPL license

## License

This repository is distributed under the terms provided in [LICENSE](LICENSE).
