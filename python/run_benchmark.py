"""
run_benchmark.py
-----------------
Automated benchmark script for the Python M/M/1 simulation.

What this script does:
    1. Runs the parallel simulation with 1, 2, 4, and 8 workers
    2. Repeats each configuration 5 times (for statistical reliability)
    3. Saves all results to ../results/python_results.csv
    4. Prints a summary table at the end

Why we run 5 trials:
    - A single run can be affected by background processes, OS scheduling,
      and other "noise" that makes the timing unreliable.
    - Running multiple trials and averaging gives more trustworthy data.

To run this script:
    python run_benchmark.py

Author: Ralph Vincent A. Camba
Course: CS 321 / CS 324 / CSE 401
"""

import csv
import os
import time
import statistics
import multiprocessing as mp

# Import the simulation function from our parallel file.
# Python finds the file in the same folder automatically.
from mm1_parallel import run_simulation, run_parallel_simulation, average_results


# ----------------------------------------------------------------------
# Configuration
# ----------------------------------------------------------------------
NUM_TRIALS = 5                  # How many times to repeat each configuration
NUM_REPLICATIONS = 8            # How many simulations per parallel run
CUSTOMERS_PER_REP = 1_000_000   # Customers in each simulation
ARRIVAL_RATE = 5.0
SERVICE_RATE = 8.0
WORKER_COUNTS = [1, 2, 4, 8]    # Worker counts to test

# Path to the results folder (one level up, then into 'results')
RESULTS_DIR = os.path.join("..", "results")
CSV_PATH = os.path.join(RESULTS_DIR, "python_results.csv")


def run_benchmark():
    """
    Runs the full benchmark and writes the results to CSV.
    """

    print("=" * 70)
    print("PYTHON BENCHMARK - M/M/1 Queue Simulation (multiprocessing)")
    print("=" * 70)
    print(f"Trials per configuration  : {NUM_TRIALS}")
    print(f"Replications per trial    : {NUM_REPLICATIONS}")
    print(f"Customers per replication : {CUSTOMERS_PER_REP:,}")
    print(f"Worker counts to test     : {WORKER_COUNTS}")
    print(f"CPU cores available       : {mp.cpu_count()}")
    print(f"Total runs to perform     : {len(WORKER_COUNTS) * NUM_TRIALS}")
    print("=" * 70)

    # Make sure the results folder exists. If not, create it.
    os.makedirs(RESULTS_DIR, exist_ok=True)

    # This list will store every single trial's result.
    all_results = []

    # ---- Run the benchmark ----
    for num_workers in WORKER_COUNTS:
        print(f"\n[ Testing with {num_workers} worker(s) ]")

        # Store the times for this worker count (used for statistics)
        trial_times = []

        for trial in range(1, NUM_TRIALS + 1):
            print(f"  Trial {trial}/{NUM_TRIALS}...", end=" ", flush=True)

            # Time the simulation
            start_time = time.perf_counter()

            results = run_parallel_simulation(
                num_replications=NUM_REPLICATIONS,
                customers_per_replication=CUSTOMERS_PER_REP,
                arrival_rate=ARRIVAL_RATE,
                service_rate=SERVICE_RATE,
                num_workers=num_workers,
            )

            end_time = time.perf_counter()
            elapsed = end_time - start_time
            trial_times.append(elapsed)

            # Get the averaged simulation results
            averaged = average_results(results)

            # Save this trial's data
            all_results.append({
                "implementation": "python_parallel",
                "workers": num_workers,
                "trial": trial,
                "execution_time": elapsed,
                "avg_waiting_time": averaged["avg_waiting_time"],
                "avg_service_time": averaged["avg_service_time"],
                "avg_system_time": averaged["avg_system_time"],
                "server_utilization": averaged["server_utilization"],
            })

            print(f"{elapsed:.4f}s")

        # ---- Show stats for this worker count ----
        avg_time = statistics.mean(trial_times)
        min_time = min(trial_times)
        # Use stdev only if we have 2+ samples (it needs variance to compute)
        std_time = statistics.stdev(trial_times) if len(trial_times) > 1 else 0.0

        print(f"  -> Average: {avg_time:.4f}s | Best: {min_time:.4f}s | StdDev: {std_time:.4f}s")

    # ---- Write results to CSV ----
    print(f"\nSaving results to: {CSV_PATH}")

    with open(CSV_PATH, "w", newline="") as csvfile:
        # The fieldnames define the column headers in the CSV
        fieldnames = [
            "implementation", "workers", "trial", "execution_time",
            "avg_waiting_time", "avg_service_time",
            "avg_system_time", "server_utilization"
        ]
        writer = csv.DictWriter(csvfile, fieldnames=fieldnames)
        writer.writeheader()
        writer.writerows(all_results)

    print(f"Saved {len(all_results)} rows to CSV.")

    # ---- Final Summary Table ----
    print("\n" + "=" * 70)
    print("FINAL SUMMARY (averaged across trials)")
    print("=" * 70)
    print(f"{'Workers':<10}{'Avg Time':<12}{'Best Time':<12}{'StdDev':<12}{'Speedup':<10}{'Efficiency':<10}")
    print("-" * 70)

    # Compute baseline (1 worker) average for speedup calculation
    baseline_times = [r["execution_time"] for r in all_results if r["workers"] == 1]
    baseline_avg = statistics.mean(baseline_times)

    for num_workers in WORKER_COUNTS:
        times = [r["execution_time"] for r in all_results if r["workers"] == num_workers]
        avg = statistics.mean(times)
        best = min(times)
        std = statistics.stdev(times) if len(times) > 1 else 0.0
        speedup = baseline_avg / avg
        efficiency = speedup / num_workers
        print(f"{num_workers:<10}{avg:<12.4f}{best:<12.4f}{std:<12.4f}{speedup:<10.4f}{efficiency:<10.4f}")

    print("=" * 70)
    print("Python benchmark complete!")


# Windows multiprocessing requires this guard
if __name__ == "__main__":
    run_benchmark()
