/*
 * mm1_parallel.cpp
 * -----------------
 * A PARALLEL simulation of an M/M/1 queueing system, written in C++
 * with OpenMP for shared-memory parallelism.
 *
 * Strategy: Replication-Based Parallelism
 *     - Run multiple complete simulations at the same time.
 *     - Each simulation uses a different random seed.
 *     - Results are averaged across all replications.
 *
 * This is the C++/OpenMP equivalent of mm1_parallel.py.
 *
 * To compile this file:
 *     g++ -O2 -fopenmp -o mm1_parallel mm1_parallel.cpp
 *
 * Note the '-fopenmp' flag — this enables OpenMP support.
 * Without it, the #pragma directives are ignored and the program
 * will run sequentially.
 *
 * To run after compiling:
 *     .\mm1_parallel.exe    (on Windows PowerShell)
 *
 * Author: Ralph Vincent A. Camba
 * Course: CS 321 / CS 324 / CSE 401
 */

#include <iostream>     // For std::cout
#include <iomanip>      // For std::fixed, std::setprecision, std::setw
#include <random>       // For std::mt19937, std::exponential_distribution
#include <chrono>       // For high-precision timing
#include <algorithm>    // For std::max
#include <vector>       // For std::vector (dynamic array)
#include <omp.h>        // OpenMP header — provides parallel directives

using namespace std;

// ----------------------------------------------------------------------
// Structure to hold the results of one simulation replication.
// ----------------------------------------------------------------------
struct SimulationResult {
    long long num_customers;
    double avg_waiting_time;
    double avg_service_time;
    double avg_system_time;
    double server_utilization;
    double simulation_end_time;
};

// ----------------------------------------------------------------------
// Runs a single M/M/1 simulation replication.
//
// This function is IDENTICAL to the one in mm1_sequential.cpp.
// The parallelism happens OUTSIDE this function, in main().
// ----------------------------------------------------------------------
SimulationResult run_simulation(long long num_customers,
                                double arrival_rate,
                                double service_rate,
                                unsigned int seed) {

    // Each thread creates its OWN random number generator with its OWN seed.
    // This is critical for thread safety — sharing a single rng would cause
    // race conditions and produce wrong results.
    mt19937 rng(seed);
    exponential_distribution<double> arrival_dist(arrival_rate);
    exponential_distribution<double> service_dist(service_rate);

    double total_waiting_time = 0.0;
    double total_service_time = 0.0;
    double total_system_time = 0.0;

    double previous_finish_time = 0.0;
    double current_arrival_time = 0.0;

    for (long long i = 0; i < num_customers; i++) {
        double inter_arrival_time = arrival_dist(rng);
        current_arrival_time += inter_arrival_time;

        double service_duration = service_dist(rng);

        double service_start_time = max(current_arrival_time, previous_finish_time);
        double service_end_time = service_start_time + service_duration;

        double waiting_time = service_start_time - current_arrival_time;
        double time_in_system = service_end_time - current_arrival_time;

        total_waiting_time += waiting_time;
        total_service_time += service_duration;
        total_system_time += time_in_system;

        previous_finish_time = service_end_time;
    }

    SimulationResult result;
    result.num_customers = num_customers;
    result.avg_waiting_time = total_waiting_time / num_customers;
    result.avg_service_time = total_service_time / num_customers;
    result.avg_system_time = total_system_time / num_customers;
    result.server_utilization = total_service_time / current_arrival_time;
    result.simulation_end_time = current_arrival_time;

    return result;
}

// ----------------------------------------------------------------------
// Runs multiple replications in parallel using OpenMP.
//
// Parameters:
//     num_replications          : how many full simulations to run
//     customers_per_replication : how many customers in each simulation
//     arrival_rate, service_rate: lambda and mu
//     num_threads               : how many OpenMP threads to use
//
// Returns:
//     A vector containing the result of each replication.
// ----------------------------------------------------------------------
vector<SimulationResult> run_parallel_simulation(int num_replications,
                                                  long long customers_per_replication,
                                                  double arrival_rate,
                                                  double service_rate,
                                                  int num_threads) {

    // Create a vector to hold all the results.
    // We pre-size it so each thread can write to its own slot
    // without conflicting with other threads.
    vector<SimulationResult> results(num_replications);

    // Tell OpenMP how many threads to use for the parallel region below.
    omp_set_num_threads(num_threads);

    // ------------------------------------------------------------------
    // THE PARALLEL MAGIC:
    // The '#pragma omp parallel for' directive tells the compiler to
    // split this for-loop's iterations across multiple threads.
    //
    // Each iteration (i = 0, 1, 2, ..., num_replications-1) is given
    // to one thread. The threads run independently and in parallel.
    //
    // Because each iteration writes to a DIFFERENT slot in 'results'
    // (results[i]), there are no race conditions — each thread has
    // its own piece of memory to work with.
    // ------------------------------------------------------------------
    #pragma omp parallel for
    for (int i = 0; i < num_replications; i++) {
        // Each replication uses a different seed (1, 2, 3, ...)
        // so each one produces a different random sequence.
        unsigned int seed = i + 1;

        results[i] = run_simulation(
            customers_per_replication,
            arrival_rate,
            service_rate,
            seed
        );
    }

    return results;
}

// ----------------------------------------------------------------------
// Averages the results from all replications.
// ----------------------------------------------------------------------
SimulationResult average_results(const vector<SimulationResult>& results) {
    SimulationResult averaged = {0, 0.0, 0.0, 0.0, 0.0, 0.0};
    int n = results.size();

    for (const auto& r : results) {
        averaged.avg_waiting_time += r.avg_waiting_time;
        averaged.avg_service_time += r.avg_service_time;
        averaged.avg_system_time += r.avg_system_time;
        averaged.server_utilization += r.server_utilization;
    }

    averaged.avg_waiting_time /= n;
    averaged.avg_service_time /= n;
    averaged.avg_system_time /= n;
    averaged.server_utilization /= n;
    averaged.num_customers = n;

    return averaged;
}

// ----------------------------------------------------------------------
// The main function.
// ----------------------------------------------------------------------
int main() {

    // ---- Simulation parameters ----
    const int NUM_REPLICATIONS = 8;
    const long long CUSTOMERS_PER_REP = 1'000'000;
    const double ARRIVAL_RATE = 5.0;
    const double SERVICE_RATE = 8.0;

    // Thread counts to test (matches our Python tests for fair comparison)
    const int thread_counts[] = {1, 2, 4, 8};
    const int num_tests = 4;

    cout << fixed << setprecision(4);

    cout << "======================================================================" << endl;
    cout << "M/M/1 Queue Simulation - PARALLEL (OpenMP) - C++" << endl;
    cout << "======================================================================" << endl;
    cout << "Total replications        : " << NUM_REPLICATIONS << endl;
    cout << "Customers per replication : " << CUSTOMERS_PER_REP << endl;
    cout << "Arrival rate (lambda)     : " << ARRIVAL_RATE << endl;
    cout << "Service rate (mu)         : " << SERVICE_RATE << endl;
    cout << "Expected utilization      : " << (ARRIVAL_RATE / SERVICE_RATE) << endl;
    cout << "Max threads available     : " << omp_get_max_threads() << endl;
    cout << "======================================================================" << endl;

    // Store execution times for each thread count
    vector<double> timing_results(num_tests);

    // Run the simulation with each thread count
    for (int t = 0; t < num_tests; t++) {
        int num_threads = thread_counts[t];

        cout << "\nRunning with " << num_threads << " thread(s)..." << endl;

        auto start_time = chrono::high_resolution_clock::now();

        vector<SimulationResult> results = run_parallel_simulation(
            NUM_REPLICATIONS,
            CUSTOMERS_PER_REP,
            ARRIVAL_RATE,
            SERVICE_RATE,
            num_threads
        );

        auto end_time = chrono::high_resolution_clock::now();
        chrono::duration<double> elapsed = end_time - start_time;
        timing_results[t] = elapsed.count();

        // Average the results across all replications
        SimulationResult averaged = average_results(results);

        cout << "  Average waiting time   : " << averaged.avg_waiting_time << endl;
        cout << "  Average service time   : " << averaged.avg_service_time << endl;
        cout << "  Average time in system : " << averaged.avg_system_time << endl;
        cout << "  Server utilization     : " << averaged.server_utilization << endl;
        cout << "  Execution time         : " << elapsed.count() << " seconds" << endl;
    }

    // ---- Performance Summary Table ----
    cout << "\n======================================================================" << endl;
    cout << "PERFORMANCE SUMMARY" << endl;
    cout << "======================================================================" << endl;
    cout << left << setw(10) << "Threads"
         << setw(15) << "Time (s)"
         << setw(15) << "Speedup"
         << setw(15) << "Efficiency" << endl;
    cout << "----------------------------------------------------------------------" << endl;

    // The baseline is the time with 1 thread
    double baseline = timing_results[0];

    for (int t = 0; t < num_tests; t++) {
        int threads = thread_counts[t];
        double elapsed = timing_results[t];
        double speedup = baseline / elapsed;
        double efficiency = speedup / threads;

        cout << left << setw(10) << threads
             << setw(15) << elapsed
             << setw(15) << speedup
             << setw(15) << efficiency << endl;
    }

    cout << "======================================================================" << endl;

    return 0;
}
