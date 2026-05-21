/*
 * run_benchmark.cpp
 * ------------------
 * Automated benchmark script for the C++ M/M/1 simulation with OpenMP.
 *
 * What this script does:
 *     1. Runs the parallel simulation with 1, 2, 4, and 8 threads
 *     2. Repeats each configuration 5 times (for statistical reliability)
 *     3. Saves all results to ../results/cpp_results.csv
 *     4. Prints a summary table at the end
 *
 * Why we run 5 trials:
 *     - A single run can be affected by background processes, OS scheduling,
 *       and other "noise" that makes the timing unreliable.
 *     - Running multiple trials gives more trustworthy data.
 *
 * To compile this script:
 *     g++ -O2 -fopenmp -o run_benchmark run_benchmark.cpp
 *
 * To run after compiling:
 *     .\run_benchmark.exe    (on Windows PowerShell)
 *
 * Author: Ralph Vincent A. Camba
 * Course: CS 321 / CS 324 / CSE 401
 */

#include <iostream>
#include <iomanip>
#include <fstream>      // For file output (CSV writing)
#include <random>
#include <chrono>
#include <algorithm>
#include <vector>
#include <cmath>        // For sqrt() in standard deviation calculation
#include <numeric>      // For std::accumulate
#include <string>
#include <omp.h>

using namespace std;

// ----------------------------------------------------------------------
// Configuration constants
// ----------------------------------------------------------------------
const int NUM_TRIALS = 5;
const int NUM_REPLICATIONS = 8;
const long long CUSTOMERS_PER_REP = 1'000'000;
const double ARRIVAL_RATE = 5.0;
const double SERVICE_RATE = 8.0;
const vector<int> THREAD_COUNTS = {1, 2, 4, 8};
const string CSV_PATH = "../results/cpp_results.csv";

// ----------------------------------------------------------------------
// Structure to hold one simulation replication's result
// ----------------------------------------------------------------------
struct SimulationResult {
    double avg_waiting_time;
    double avg_service_time;
    double avg_system_time;
    double server_utilization;
};

// ----------------------------------------------------------------------
// Structure to hold one trial's complete data
// ----------------------------------------------------------------------
struct TrialResult {
    int workers;
    int trial;
    double execution_time;
    double avg_waiting_time;
    double avg_service_time;
    double avg_system_time;
    double server_utilization;
};

// ----------------------------------------------------------------------
// Runs a single M/M/1 simulation replication.
// ----------------------------------------------------------------------
SimulationResult run_simulation(long long num_customers,
                                double arrival_rate,
                                double service_rate,
                                unsigned int seed) {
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
    result.avg_waiting_time = total_waiting_time / num_customers;
    result.avg_service_time = total_service_time / num_customers;
    result.avg_system_time = total_system_time / num_customers;
    result.server_utilization = total_service_time / current_arrival_time;
    return result;
}

// ----------------------------------------------------------------------
// Runs N replications in parallel using OpenMP.
// Returns the averaged results across all replications.
// ----------------------------------------------------------------------
SimulationResult run_parallel_replications(int num_threads) {
    vector<SimulationResult> results(NUM_REPLICATIONS);

    omp_set_num_threads(num_threads);

    #pragma omp parallel for
    for (int i = 0; i < NUM_REPLICATIONS; i++) {
        unsigned int seed = i + 1;
        results[i] = run_simulation(CUSTOMERS_PER_REP, ARRIVAL_RATE, SERVICE_RATE, seed);
    }

    // Average the results across all replications
    SimulationResult averaged = {0.0, 0.0, 0.0, 0.0};
    for (const auto& r : results) {
        averaged.avg_waiting_time += r.avg_waiting_time;
        averaged.avg_service_time += r.avg_service_time;
        averaged.avg_system_time += r.avg_system_time;
        averaged.server_utilization += r.server_utilization;
    }
    averaged.avg_waiting_time /= NUM_REPLICATIONS;
    averaged.avg_service_time /= NUM_REPLICATIONS;
    averaged.avg_system_time /= NUM_REPLICATIONS;
    averaged.server_utilization /= NUM_REPLICATIONS;
    return averaged;
}

// ----------------------------------------------------------------------
// Helper: calculate mean of a vector of doubles
// ----------------------------------------------------------------------
double mean(const vector<double>& values) {
    double sum = accumulate(values.begin(), values.end(), 0.0);
    return sum / values.size();
}

// ----------------------------------------------------------------------
// Helper: calculate standard deviation of a vector of doubles
// ----------------------------------------------------------------------
double stdev(const vector<double>& values) {
    if (values.size() < 2) return 0.0;
    double m = mean(values);
    double sum_squared_diff = 0.0;
    for (double v : values) {
        sum_squared_diff += (v - m) * (v - m);
    }
    // Sample standard deviation (n-1 in denominator)
    return sqrt(sum_squared_diff / (values.size() - 1));
}

// ----------------------------------------------------------------------
// Helper: minimum of a vector of doubles
// ----------------------------------------------------------------------
double minimum(const vector<double>& values) {
    return *min_element(values.begin(), values.end());
}

// ----------------------------------------------------------------------
// Main function
// ----------------------------------------------------------------------
int main() {
    cout << fixed << setprecision(4);

    cout << "======================================================================" << endl;
    cout << "C++ BENCHMARK - M/M/1 Queue Simulation (OpenMP)" << endl;
    cout << "======================================================================" << endl;
    cout << "Trials per configuration  : " << NUM_TRIALS << endl;
    cout << "Replications per trial    : " << NUM_REPLICATIONS << endl;
    cout << "Customers per replication : " << CUSTOMERS_PER_REP << endl;
    cout << "Thread counts to test     : ";
    for (int t : THREAD_COUNTS) cout << t << " ";
    cout << endl;
    cout << "Max threads available     : " << omp_get_max_threads() << endl;
    cout << "Total runs to perform     : " << (THREAD_COUNTS.size() * NUM_TRIALS) << endl;
    cout << "======================================================================" << endl;

    // Collect all trial results
    vector<TrialResult> all_results;

    // Run the benchmark for each thread count
    for (int num_threads : THREAD_COUNTS) {
        cout << "\n[ Testing with " << num_threads << " thread(s) ]" << endl;

        vector<double> trial_times;

        for (int trial = 1; trial <= NUM_TRIALS; trial++) {
            cout << "  Trial " << trial << "/" << NUM_TRIALS << "... " << flush;

            auto start_time = chrono::high_resolution_clock::now();

            SimulationResult averaged = run_parallel_replications(num_threads);

            auto end_time = chrono::high_resolution_clock::now();
            chrono::duration<double> elapsed = end_time - start_time;
            double elapsed_seconds = elapsed.count();

            trial_times.push_back(elapsed_seconds);

            // Save this trial's data
            TrialResult tr;
            tr.workers = num_threads;
            tr.trial = trial;
            tr.execution_time = elapsed_seconds;
            tr.avg_waiting_time = averaged.avg_waiting_time;
            tr.avg_service_time = averaged.avg_service_time;
            tr.avg_system_time = averaged.avg_system_time;
            tr.server_utilization = averaged.server_utilization;
            all_results.push_back(tr);

            cout << elapsed_seconds << "s" << endl;
        }

        // Stats for this thread count
        double avg = mean(trial_times);
        double best = minimum(trial_times);
        double sd = stdev(trial_times);

        cout << "  -> Average: " << avg << "s | Best: " << best
             << "s | StdDev: " << sd << "s" << endl;
    }

    // ---- Write results to CSV ----
    cout << "\nSaving results to: " << CSV_PATH << endl;

    ofstream csv_file(CSV_PATH);
    if (!csv_file.is_open()) {
        cerr << "ERROR: Could not open " << CSV_PATH << " for writing." << endl;
        cerr << "Make sure the '../results/' folder exists." << endl;
        return 1;
    }

    // Write header
    csv_file << "implementation,workers,trial,execution_time,"
             << "avg_waiting_time,avg_service_time,avg_system_time,"
             << "server_utilization" << endl;

    // Write data rows
    csv_file << fixed << setprecision(6);
    for (const auto& r : all_results) {
        csv_file << "cpp_parallel,"
                 << r.workers << ","
                 << r.trial << ","
                 << r.execution_time << ","
                 << r.avg_waiting_time << ","
                 << r.avg_service_time << ","
                 << r.avg_system_time << ","
                 << r.server_utilization << endl;
    }
    csv_file.close();

    cout << "Saved " << all_results.size() << " rows to CSV." << endl;

    // ---- Final Summary Table ----
    cout << "\n======================================================================" << endl;
    cout << "FINAL SUMMARY (averaged across trials)" << endl;
    cout << "======================================================================" << endl;
    cout << left << setw(10) << "Threads"
         << setw(12) << "Avg Time"
         << setw(12) << "Best Time"
         << setw(12) << "StdDev"
         << setw(10) << "Speedup"
         << setw(10) << "Efficiency" << endl;
    cout << "----------------------------------------------------------------------" << endl;

    // Compute baseline (1 thread) average for speedup
    vector<double> baseline_times;
    for (const auto& r : all_results) {
        if (r.workers == 1) baseline_times.push_back(r.execution_time);
    }
    double baseline_avg = mean(baseline_times);

    for (int num_threads : THREAD_COUNTS) {
        vector<double> times;
        for (const auto& r : all_results) {
            if (r.workers == num_threads) times.push_back(r.execution_time);
        }
        double avg = mean(times);
        double best = minimum(times);
        double sd = stdev(times);
        double speedup = baseline_avg / avg;
        double efficiency = speedup / num_threads;

        cout << left << setw(10) << num_threads
             << setw(12) << avg
             << setw(12) << best
             << setw(12) << sd
             << setw(10) << speedup
             << setw(10) << efficiency << endl;
    }

    cout << "======================================================================" << endl;
    cout << "C++ benchmark complete!" << endl;

    return 0;
}
