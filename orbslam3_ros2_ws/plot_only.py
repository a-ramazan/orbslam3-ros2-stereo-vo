#!/usr/bin/env python3
import subprocess, os

data_dir = "/workspace/data/00"
gt_file = os.path.join(data_dir, "gt_tum.txt")
traj_full = os.path.join(data_dir, "trajectory_full.txt")
out_dir = os.path.join(data_dir, "comparison")
os.makedirs(out_dir, exist_ok=True)

frames_list = [400, 800, 1200, 1600, 2000]

results = {"frames": frames_list, "ate": [], "rpe": []}

with open(traj_full) as f:
    traj_lines = f.readlines()
with open(gt_file) as f:
    gt_lines = f.readlines()

for n in frames_list:
    print(f"Evaluating {n} frames...")
    
    traj_part = f"/tmp/t_{n}.txt"
    with open(traj_part, 'w') as f:
        f.writelines(traj_lines[:n])
    
    gt_part = f"/tmp/gt_{n}.txt"
    with open(gt_part, 'w') as f:
        f.writelines(gt_lines[:n])
    
    r = subprocess.run(["evo_ape", "tum", gt_part, traj_part, "--align"], capture_output=True, text=True)
    for line in (r.stdout + r.stderr).split('\n'):
        if 'rmse' in line.lower():
            try:
                results["ate"].append(float(line.split()[1]))
                print(f"  ATE RMSE: {results['ate'][-1]:.2f} m")
            except: pass
            break
    
    r = subprocess.run(["evo_rpe", "tum", gt_part, traj_part, "--align"], capture_output=True, text=True)
    for line in (r.stdout + r.stderr).split('\n'):
        if 'rmse' in line.lower():
            try:
                results["rpe"].append(float(line.split()[1]))
                print(f"  RPE RMSE: {results['rpe'][-1]:.2f} m")
            except: pass
            break

# Графики
print("Building plots...")
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt

F = results["frames"]
A = results["ate"]
R = results["rpe"]

fig, axes = plt.subplots(1, 3, figsize=(15, 5))

axes[0].plot(F, A, 'b-o', linewidth=2, markersize=10)
axes[0].set_xlabel('Frames')
axes[0].set_ylabel('ATE RMSE (m)')
axes[0].set_title('Absolute Trajectory Error')
axes[0].grid(True)
axes[0].set_xticks(F)

axes[1].plot(F, R, 'r-o', linewidth=2, markersize=10)
axes[1].set_xlabel('Frames')
axes[1].set_ylabel('RPE RMSE (m)')
axes[1].set_title('Relative Pose Error')
axes[1].grid(True)
axes[1].set_xticks(F)

axes[2].plot(F, A, 'b-o', label='ATE RMSE')
axes[2].plot(F, R, 'r-o', label='RPE RMSE')
axes[2].set_xlabel('Frames')
axes[2].set_ylabel('Error (m)')
axes[2].set_title('Combined')
axes[2].legend()
axes[2].grid(True)
axes[2].set_xticks(F)

plt.tight_layout()
plot_path = os.path.join(out_dir, "comparison_400.pdf")
plt.savefig(plot_path)
print(f"Saved: {plot_path}")

print(f"\n{'Frames':<10} {'ATE RMSE':<12} {'RPE RMSE':<12}")
print("-"*34)
for i in range(len(F)):
    print(f"{F[i]:<10} {A[i]:<12.2f} {R[i]:<12.2f}")