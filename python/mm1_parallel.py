"""
mm1_parallel.py
----------------
A PARALLEL simulation of an M/M/1 queueing system using Python's
multiprocessing module.

Strategy: Replication-Based Parallelism
    - Instead of splitting a single simulation across cores,
      we run MULTIPLE complete simulations in parallel.
    - Each simulation uses a different random seed.
    - The results from all replications are then averaged.

This is the same simulation logic as mm1_sequential.py.
The only difference is HOW the work is distributed.

Author: Ralph Vincent A. Camba
Course: CS 321 / CS 324 / CSE 401
"""

import random
import time
import multiprocessing as mp


def run_simulation(args):
    """
    Runs a single M/M/1 simulation replication.

    NOTE: This function takes a single argument (a tuple) because
    multiprocessing.Pool.map() passes one argument at a time.
    We unpack the tuple inside the function.

    Parameters:
        args : a tuple of (num_customers, arrival_rate, service_rate, seed)

    Returns:
        A dictionary containing the simulation results.
    """

    # Unpack the arguments from the tuple
    num_customers, arrival_rate, service_rate, seed = args

    # Create a random number generator with the given seed.
    # Each worker process gets a DIFFERENT seed, so each one produces
    # a different random sequence (this is the whole point of running
    # multiple replications).
    rng = random.Random(seed)

    # Variables to track totals
    total_waiting_time = 0.0
    total_service_time = 0.0
    total_system_time = 0.0

    # Track previous customer's finish time and current arrival time
    previous_finish_time = 0.0
    current_arrival_time = 0.0

    # Run the simulation for each customer
    for _ in range(num_customers):
        # Generate the time until the next arrival (exponential distribution)
        inter_arrival_time = rng.expovariate(arrival_rate)
        current_arrival_time += inter_arrival_time

        # Generate this customer's service duration
        service_duration = rng.expovariate(service_rate)

        # The customer starts service when they arrive OR when the
        # previous customer finishes — whichever is later.
        service_start_time = max(current_arrival_time, previous_finish_time)
        service_end_time = service_start_time + service_duration

        # Calculate this customer's stats
        waiting_time = service_start_time - current_arrival_time
        time_in_system = service_end_time - current_arrival_time

        # Add to totals
        total_waiting_time += waiting_time
        total_service_time += service_duration
        total_system_time += time_in_system

        # Update for the next customer
        previous_finish_time = service_end_time

    # Return this replication's averages
    return {
        "num_customers": num_customers,
        "avg_waiting_time": total_waiting_time / num_customers,
        "avg_service_time": total_service_time / num_customers,
        "avg_system_time": total_system_time / num_customers,
        "server_utilization": total_service_time / current_arrival_time,
        "simulation_end_time": current_arrival_time,
    }


def run_parallel_simulation(num_replications, customers_per_replication,
                            arrival_rate, service_rate, num_workers):
    """
    Runs multiple simulation replications in parallel.

    Parameters:
        num_replications          : how many full simulations to run
        customers_per_replication : how many customers in each simulation
        arrival_rate              : lambda
        service_rate              : mu
        num_workers               : how many parallel processes to use

    Returns:
        A list of result dictionaries (one per replication).
    """

    # Prepare the arguments for each replication.
    # Each replication gets a DIFFERENT seed (1, 2, 3, ...)
    # so each one produces a different random sequence.
    tasks = [
        (customers_per_replication, arrival_rate, service_rate, seed)
        for seed in range(1, num_replications + 1)
    ]

    # Create a pool of worker processes.
    # The 'with' statement makes sure the pool is properly closed
    # after the work is done.
    with mp.Pool(processes=num_workers) as pool:
        # pool.map() distributes the tasks across the worker processes.
        # Each worker calls run_simulation() with one task at a time.
        # The results come back in the same order as the tasks.
        results = pool.map(run_simulation, tasks)

    return results


def average_results(results):
    """
    Averages the results from all replications.

    Returns:
        A dictionary with the averaged values.
    """
    n = len(results)
    return {
        "num_replications": n,
        "avg_waiting_time": sum(r["avg_waiting_time"] for r in results) / n,
        "avg_service_time": sum(r["avg_service_time"] for r in results) / n,
        "avg_system_time": sum(r["avg_system_time"] for r in results) / n,
        "server_utilization": sum(r["server_utilization"] for r in results) / n,
    }


def main():
    """
    The main function. Runs the parallel simulation with different
    numbers of workers and shows how the execution time changes.
    """

    # ---- Simulation parameters ----
    NUM_REPLICATIONS = 8                # Total number of full simulations to run
    CUSTOMERS_PER_REP = 1_000_000       # Customers in each simulation
    ARRIVAL_RATE = 5.0
    SERVICE_RATE = 8.0

    # Number of parallel workers to test.
    # We will run the experiment with 1, 2, 4, and 8 workers
    # so we can see how the program scales.
    WORKER_COUNTS = [1, 2, 4, 8]

    print("=" * 70)
    print("M/M/1 Queue Simulation - PARALLEL (Multiprocessing)")
    print("=" * 70)
    print(f"Total replications        : {NUM_REPLICATIONS}")
    print(f"Customers per replication : {CUSTOMERS_PER_REP:,}")
    print(f"Arrival rate (lambda)     : {ARRIVAL_RATE}")
    print(f"Service rate (mu)         : {SERVICE_RATE}")
    print(f"Expected utilization      : {ARRIVAL_RATE / SERVICE_RATE:.4f}")
    print(f"CPU cores available       : {mp.cpu_count()}")
    print("=" * 70)

    # Store timing results for comparison
    timing_results = {}

    # Run the simulation with each worker count
    for num_workers in WORKER_COUNTS:
        print(f"\nRunning with {num_workers} worker(s)...")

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
        timing_results[num_workers] = elapsed

        # Average the results across all replications
        averaged = average_results(results)

        print(f"  Average waiting time   : {averaged['avg_waiting_time']:.4f}")
        print(f"  Average service time   : {averaged['avg_service_time']:.4f}")
        print(f"  Average time in system : {averaged['avg_system_time']:.4f}")
        print(f"  Server utilization     : {averaged['server_utilization']:.4f}")
        print(f"  Execution time         : {elapsed:.4f} seconds")

    # ---- Summary table ----
    print("\n" + "=" * 70)
    print("PERFORMANCE SUMMARY")
    print("=" * 70)
    print(f"{'Workers':<10}{'Time (s)':<15}{'Speedup':<15}{'Efficiency':<15}")
    print("-" * 70)

    # The baseline is the time with 1 worker
    baseline = timing_results[1]

    for num_workers in WORKER_COUNTS:
        elapsed = timing_results[num_workers]
        # Speedup = how many times faster than 1 worker
        speedup = baseline / elapsed
        # Efficiency = how well we used the extra workers (1.0 = perfect)
        efficiency = speedup / num_workers
        print(f"{num_workers:<10}{elapsed:<15.4f}{speedup:<15.4f}{efficiency:<15.4f}")

    print("=" * 70)


# IMPORTANT: On Windows, multiprocessing REQUIRES this guard.
# Without it, child processes will try to re-run main() and crash.
if __name__ == "__main__":
    main()
