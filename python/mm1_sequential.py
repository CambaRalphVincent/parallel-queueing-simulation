"""
mm1_sequential.py
------------------
A single-threaded (sequential) simulation of an M/M/1 queueing system.

M/M/1 means:
    - M: Markovian (random/exponential) arrival times
    - M: Markovian (random/exponential) service times
    - 1: One server (one cashier)

This program will be used as the BASELINE.
Later, we will compare it against the PARALLEL version
to see how much faster parallelism makes the simulation.

Author: Ralph Vincent A. Camba
Course: CS 321 / CS 324 / CSE 401
"""

import random
import time


def run_simulation(num_customers, arrival_rate, service_rate, seed):
    """
    Runs a single M/M/1 simulation replication.

    Parameters:
        num_customers : how many customers to simulate
        arrival_rate  : average customers per unit time (lambda)
        service_rate  : average customers served per unit time (mu)
        seed          : random seed (so results can be reproduced)

    Returns:
        A dictionary containing the simulation results.
    """

    # Create a random number generator with a fixed seed.
    # Using a seed makes the simulation reproducible — the same seed
    # will always produce the same sequence of random numbers.
    rng = random.Random(seed)

    # Variables to track totals (we will compute averages at the end)
    total_waiting_time = 0.0
    total_service_time = 0.0
    total_system_time = 0.0

    # Track when the previous customer finished being served.
    # We start at time 0 (no one has been served yet).
    previous_finish_time = 0.0

    # Track the simulation clock (the time of the latest event)
    current_arrival_time = 0.0

    # Run the simulation for each customer
    for _ in range(num_customers):

        # ---- Step 1: Generate the time until the next arrival ----
        # In an exponential distribution, the average gap is 1 / arrival_rate
        inter_arrival_time = rng.expovariate(arrival_rate)
        current_arrival_time += inter_arrival_time

        # ---- Step 2: Generate how long this customer's service takes ----
        service_duration = rng.expovariate(service_rate)

        # ---- Step 3: Determine when service starts ----
        # The customer must wait if the server is still busy with the previous one.
        service_start_time = max(current_arrival_time, previous_finish_time)

        # ---- Step 4: Determine when service ends ----
        service_end_time = service_start_time + service_duration

        # ---- Step 5: Calculate this customer's stats ----
        waiting_time = service_start_time - current_arrival_time
        time_in_system = service_end_time - current_arrival_time

        # ---- Step 6: Add to totals ----
        total_waiting_time += waiting_time
        total_service_time += service_duration
        total_system_time += time_in_system

        # ---- Step 7: Update for the next customer ----
        previous_finish_time = service_end_time

    # ---- Compute the averages ----
    avg_waiting_time = total_waiting_time / num_customers
    avg_service_time = total_service_time / num_customers
    avg_system_time = total_system_time / num_customers

    # Server utilization = total time the server was busy / total simulation time
    server_utilization = total_service_time / current_arrival_time

    # Return all the results in a dictionary
    return {
        "num_customers": num_customers,
        "avg_waiting_time": avg_waiting_time,
        "avg_service_time": avg_service_time,
        "avg_system_time": avg_system_time,
        "server_utilization": server_utilization,
        "simulation_end_time": current_arrival_time,
    }


def main():
    """
    The main function. This is where the program starts when you run the file.
    """

    # ---- Simulation parameters ----
    NUM_CUSTOMERS = 1_000_000   # One million customers
    ARRIVAL_RATE = 5.0          # lambda: average 5 customers per time unit
    SERVICE_RATE = 8.0          # mu: server handles 8 customers per time unit
    RANDOM_SEED = 42            # Any fixed number works (42 is a common choice)

    print("=" * 60)
    print("M/M/1 Queue Simulation - SEQUENTIAL (Single-Threaded)")
    print("=" * 60)
    print(f"Number of customers : {NUM_CUSTOMERS:,}")
    print(f"Arrival rate (lambda): {ARRIVAL_RATE}")
    print(f"Service rate (mu)   : {SERVICE_RATE}")
    print(f"Expected utilization: {ARRIVAL_RATE / SERVICE_RATE:.4f}")
    print("-" * 60)

    # ---- Time how long the simulation takes ----
    start_time = time.perf_counter()

    results = run_simulation(
        num_customers=NUM_CUSTOMERS,
        arrival_rate=ARRIVAL_RATE,
        service_rate=SERVICE_RATE,
        seed=RANDOM_SEED,
    )

    end_time = time.perf_counter()
    elapsed_seconds = end_time - start_time

    # ---- Display the results ----
    print("RESULTS:")
    print(f"  Average waiting time   : {results['avg_waiting_time']:.4f}")
    print(f"  Average service time   : {results['avg_service_time']:.4f}")
    print(f"  Average time in system : {results['avg_system_time']:.4f}")
    print(f"  Server utilization     : {results['server_utilization']:.4f}")
    print("-" * 60)
    print(f"Execution time: {elapsed_seconds:.4f} seconds")
    print("=" * 60)


# This is a standard Python pattern. It means:
# "Only run main() if this file is executed directly,
#  not when it is imported into another file."
if __name__ == "__main__":
    main()
