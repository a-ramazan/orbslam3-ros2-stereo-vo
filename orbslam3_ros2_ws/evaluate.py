#!/usr/bin/env python3
import argparse
import os
import subprocess
import sys


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        description="Evaluate an ORB-SLAM3 trajectory against KITTI ground truth using evo."
    )
    parser.add_argument(
        "--dataset-dir",
        default="/workspace/kitti_00",
        help="Directory containing gt_tum.txt and the stereo images.",
    )
    parser.add_argument(
        "--estimated-trajectory",
        default="/workspace/orbslam3_ros2_ws/trajectory_tum.txt",
        help="Path to the estimated trajectory file produced by the SLAM run.",
    )
    parser.add_argument(
        "--output-dir",
        default=None,
        help="Directory for evo reports. Defaults to <dataset-dir>/evaluation.",
    )
    return parser


def main() -> int:
    args = build_parser().parse_args()
    gt_file = os.path.join(args.dataset_dir, "gt_tum.txt")
    est_file = args.estimated_trajectory
    out_dir = args.output_dir or os.path.join(args.dataset_dir, "evaluation")

    os.makedirs(out_dir, exist_ok=True)

    if not os.path.exists(gt_file):
        print(f"ERROR: Ground truth not found: {gt_file}")
        return 1
    if not os.path.exists(est_file):
        print(f"ERROR: Estimated trajectory not found: {est_file}")
        return 1

    print("=" * 50)
    print("ORB-SLAM3 Accuracy Evaluation")
    print("=" * 50)

    print("\n[1/2] Absolute Trajectory Error (ATE)...")
    subprocess.run(
        [
            "evo_ape",
            "tum",
            gt_file,
            est_file,
            "--plot",
            "--plot_mode",
            "xy",
            "--save_plot",
            os.path.join(out_dir, "ate_plot.pdf"),
            "--save_results",
            os.path.join(out_dir, "ate_results.zip"),
        ],
        check=True,
    )

    print("\n[2/2] Relative Pose Error (RPE)...")
    subprocess.run(
        [
            "evo_rpe",
            "tum",
            gt_file,
            est_file,
            "--plot",
            "--plot_mode",
            "xy",
            "--save_plot",
            os.path.join(out_dir, "rpe_plot.pdf"),
            "--save_results",
            os.path.join(out_dir, "rpe_results.zip"),
        ],
        check=True,
    )

    print("\n" + "=" * 50)
    print("Results saved to:", out_dir)
    print("Plots: ate_plot.pdf, rpe_plot.pdf")
    print("=" * 50)

    print("\nATE metrics:")
    subprocess.run(["evo_ape", "tum", gt_file, est_file, "--verbose"], check=True)

    print("\nRPE metrics:")
    subprocess.run(["evo_rpe", "tum", gt_file, est_file, "--verbose"], check=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())
