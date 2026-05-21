"""
generate_chart.py
------------------
Reads the benchmark CSV files from ../results/ and generates a
side-by-side comparison chart showing:
    - Left panel: Execution time vs number of workers (log scale)
    - Right panel: Speedup vs number of workers

The chart is saved as ../results/comparison_chart.png.

To run this script:
    python generate_chart.py

Requirements:
    pip install matplotlib

Author: Ralph Vincent A. Camba
Course: CS 321 / CS 324 / CSE 401
"""

import csv
import os
import statistics
import matplotlib.pyplot as plt


# Paths to the CSV files (one level up, in the results folder)
RESULTS_DIR = os.path.join("..", "results")
PYTHON_CSV = os.path.join(RESULTS_DIR, "python_results.csv")
CPP_CSV = os.path.join(RESULTS_DIR, "cpp_results.csv")
OUTPUT_CHART = os.path.join(RESULTS_DIR, "comparison_chart.png")


def load_csv(filepath):
    """
    Reads a benchmark CSV and groups execution times by worker count.

    Returns a dictionary like:
        {1: [4.45, 4.44, ...], 2: [2.34, 2.35, ...], ...}
    """
    times_by_workers = {}
    with open(filepath, "r") as f:
        reader = csv.DictReader(f)
        for row in reader:
            workers = int(row["workers"])
            time_val = float(row["execution_time"])
            if workers not in times_by_workers:
                times_by_workers[workers] = []
            times_by_workers[workers].append(time_val)
    return times_by_workers


def compute_summary(times_by_workers):
    """
    Returns a list of (workers, avg_time, speedup) tuples,
    sorted by worker count.
    """
    workers_list = sorted(times_by_workers.keys())
    avg_times = [statistics.mean(times_by_workers[w]) for w in workers_list]

    # Speedup is calculated relative to 1 worker
    baseline = avg_times[0]
    speedups = [baseline / t for t in avg_times]

    return workers_list, avg_times, speedups


def main():
    # ---- Check that the CSV files exist ----
    if not os.path.exists(PYTHON_CSV):
        print(f"ERROR: Could not find {PYTHON_CSV}")
        print("Run the Python benchmark first.")
        return
    if not os.path.exists(CPP_CSV):
        print(f"ERROR: Could not find {CPP_CSV}")
        print("Run the C++ benchmark first.")
        return

    # ---- Load the data ----
    print("Loading benchmark data...")
    python_data = load_csv(PYTHON_CSV)
    cpp_data = load_csv(CPP_CSV)

    py_workers, py_times, py_speedups = compute_summary(python_data)
    cpp_workers, cpp_times, cpp_speedups = compute_summary(cpp_data)

    # ---- Create the figure with two side-by-side panels ----
    fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(12, 5))

    # ---- LEFT PANEL: Execution Time ----
    ax1.plot(py_workers, py_times, marker="o", linewidth=2,
             markersize=8, label="Python (multiprocessing)", color="#3776AB")
    ax1.plot(cpp_workers, cpp_times, marker="s", linewidth=2,
             markersize=8, label="C++ (OpenMP)", color="#F34B7D")

    ax1.set_xlabel("Number of Workers / Threads", fontsize=11)
    ax1.set_ylabel("Execution Time (seconds)", fontsize=11)
    ax1.set_title("Execution Time Comparison", fontsize=13, fontweight="bold")
    ax1.set_yscale("log")  # Log scale because Python and C++ differ by ~20×
    ax1.set_xticks(py_workers)
    ax1.grid(True, alpha=0.3)
    ax1.legend(fontsize=10, loc="upper right")

    # Add data labels on each point
    for w, t in zip(py_workers, py_times):
        ax1.annotate(f"{t:.3f}s", (w, t), textcoords="offset points",
                     xytext=(0, 10), ha="center", fontsize=8, color="#3776AB")
    for w, t in zip(cpp_workers, cpp_times):
        ax1.annotate(f"{t:.3f}s", (w, t), textcoords="offset points",
                     xytext=(0, -15), ha="center", fontsize=8, color="#F34B7D")

    # ---- RIGHT PANEL: Speedup ----
    ax2.plot(py_workers, py_speedups, marker="o", linewidth=2,
             markersize=8, label="Python (multiprocessing)", color="#3776AB")
    ax2.plot(cpp_workers, cpp_speedups, marker="s", linewidth=2,
             markersize=8, label="C++ (OpenMP)", color="#F34B7D")

    # Draw the "ideal linear speedup" line for reference
    ax2.plot(py_workers, py_workers, linestyle="--", color="gray",
             alpha=0.6, label="Ideal Linear Speedup")

    ax2.set_xlabel("Number of Workers / Threads", fontsize=11)
    ax2.set_ylabel("Speedup (relative to 1 worker)", fontsize=11)
    ax2.set_title("Parallel Speedup Comparison", fontsize=13, fontweight="bold")
    ax2.set_xticks(py_workers)
    ax2.grid(True, alpha=0.3)
    ax2.legend(fontsize=10, loc="upper left")

    # Add data labels on each point
    for w, s in zip(py_workers, py_speedups):
        ax2.annotate(f"{s:.2f}x", (w, s), textcoords="offset points",
                     xytext=(0, 10), ha="center", fontsize=8, color="#3776AB")
    for w, s in zip(cpp_workers, cpp_speedups):
        ax2.annotate(f"{s:.2f}x", (w, s), textcoords="offset points",
                     xytext=(0, -15), ha="center", fontsize=8, color="#F34B7D")

    # ---- Main title for the whole figure ----
    fig.suptitle("Parallel M/M/1 Queueing Simulation: Python vs C++",
                 fontsize=15, fontweight="bold", y=1.02)

    plt.tight_layout()

    # ---- Save the chart ----
    plt.savefig(OUTPUT_CHART, dpi=150, bbox_inches="tight")
    print(f"Chart saved to: {OUTPUT_CHART}")

    # ---- Print summary to console ----
    print("\n" + "=" * 60)
    print("COMPARISON SUMMARY")
    print("=" * 60)
    print(f"{'Workers':<10}{'Python (s)':<14}{'C++ (s)':<14}{'C++ Faster By':<15}")
    print("-" * 60)
    for w, py_t, cpp_t in zip(py_workers, py_times, cpp_times):
        ratio = py_t / cpp_t
        print(f"{w:<10}{py_t:<14.4f}{cpp_t:<14.4f}{ratio:.2f}x")
    print("=" * 60)


if __name__ == "__main__":
    main()
