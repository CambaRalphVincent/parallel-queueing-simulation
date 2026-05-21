/*
 * mm1_sequential.cpp
 * -------------------
 * A single-threaded (sequential) simulation of an M/M/1 queueing system,
 * written in C++.
 *
 * This is the C++ equivalent of mm1_sequential.py.
 * The simulation logic is exactly the same — only the syntax is different.
 *
 * M/M/1 means:
 *     - M: Markovian (random/exponential) arrival times
 *     - M: Markovian (random/exponential) service times
 *     - 1: One server (one cashier)
 *
 * To compile this file:
 *     g++ -O2 -o mm1_sequential mm1_sequential.cpp
 *
 * To run after compiling:
 *     ./mm1_sequential        (on Linux/Mac)
 *     .\mm1_sequential.exe    (on Windows PowerShell)
 *
 * Author: Ralph Vincent A. Camba
 * Course: CS 321 / CS 324 / CSE 401
 */

#include <iostream>     // For std::cout (printing to console)
#include <iomanip>      // For std::fixed, std::setprecision (number formatting)
#include <random>       // For random number generation
#include <chrono>       // For high-precision timing
#include <algorithm>    // For std::max

// 'using namespace std' lets us write 'cout' instead of 'std::cout' everywhere.
// In larger projects, this is sometimes avoided, but for a single-file
// program it makes the code easier to read.
using namespace std;

// ----------------------------------------------------------------------
// A simple structure to hold the simulation results.
// Think of it like a Python dictionary, but with fixed field names.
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
// Parameters:
//     num_customers : how many customers to simulate
//     arrival_rate  : average customers per unit time (lambda)
//     service_rate  : average customers served per unit time (mu)
//     seed          : random seed (for reproducibility)
//
// Returns:
//     A SimulationResult struct containing the averaged statistics.
// ----------------------------------------------------------------------
SimulationResult run_simulation(long long num_customers,
                                double arrival_rate,
                                double service_rate,
                                unsigned int seed) {

    // Create a Mersenne Twister random number generator with the given seed.
    // std::mt19937 is the C++ standard for high-quality pseudo-random numbers.
    mt19937 rng(seed);

    // Create the exponential distributions for arrivals and service times.
    // The parameter is the "rate" (lambda or mu in queueing theory).
    exponential_distribution<double> arrival_dist(arrival_rate);
    exponential_distribution<double> service_dist(service_rate);

    // Variables to track totals (we will compute averages at the end)
    double total_waiting_time = 0.0;
    double total_service_time = 0.0;
    double total_system_time = 0.0;

    // Track when the previous customer finished being served.
    double previous_finish_time = 0.0;

    // Track the simulation clock (the time of the latest arrival event)
    double current_arrival_time = 0.0;

    // Run the simulation for each customer
    for (long long i = 0; i < num_customers; i++) {

        // ---- Step 1: Generate the time until the next arrival ----
        double inter_arrival_time = arrival_dist(rng);
        current_arrival_time += inter_arrival_time;

        // ---- Step 2: Generate how long this customer's service takes ----
        double service_duration = service_dist(rng);

        // ---- Step 3: Determine when service starts ----
        // The customer must wait if the server is still busy.
        double service_start_time = max(current_arrival_time, previous_finish_time);

        // ---- Step 4: Determine when service ends ----
        double service_end_time = service_start_time + service_duration;

        // ---- Step 5: Calculate this customer's stats ----
        double waiting_time = service_start_time - current_arrival_time;
        double time_in_system = service_end_time - current_arrival_time;

        // ---- Step 6: Add to totals ----
        total_waiting_time += waiting_time;
        total_service_time += service_duration;
        total_system_time += time_in_system;

        // ---- Step 7: Update for the next customer ----
        previous_finish_time = service_end_time;
    }

    // ---- Compute the averages and return them ----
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
// The main function — the entry point of every C++ program.
// ----------------------------------------------------------------------
int main() {

    // ---- Simulation parameters ----
    const long long NUM_CUSTOMERS = 1'000'000;   // One million customers
    const double ARRIVAL_RATE = 5.0;             // lambda
    const double SERVICE_RATE = 8.0;             // mu
    const unsigned int RANDOM_SEED = 42;         // Fixed seed for reproducibility

    // Tell cout to display numbers with 4 decimal places.
    cout << fixed << setprecision(4);

    cout << "============================================================" << endl;
    cout << "M/M/1 Queue Simulation - SEQUENTIAL (Single-Threaded) - C++" << endl;
    cout << "============================================================" << endl;
    cout << "Number of customers : " << NUM_CUSTOMERS << endl;
    cout << "Arrival rate (lambda): " << ARRIVAL_RATE << endl;
    cout << "Service rate (mu)   : " << SERVICE_RATE << endl;
    cout << "Expected utilization: " << (ARRIVAL_RATE / SERVICE_RATE) << endl;
    cout << "------------------------------------------------------------" << endl;

    // ---- Time how long the simulation takes ----
    // chrono is the C++ standard library for measuring time.
    auto start_time = chrono::high_resolution_clock::now();

    SimulationResult results = run_simulation(
        NUM_CUSTOMERS,
        ARRIVAL_RATE,
        SERVICE_RATE,
        RANDOM_SEED
    );

    auto end_time = chrono::high_resolution_clock::now();

    // Calculate elapsed time in seconds (as a double for precision).
    chrono::duration<double> elapsed = end_time - start_time;

    // ---- Display the results ----
    cout << "RESULTS:" << endl;
    cout << "  Average waiting time   : " << results.avg_waiting_time << endl;
    cout << "  Average service time   : " << results.avg_service_time << endl;
    cout << "  Average time in system : " << results.avg_system_time << endl;
    cout << "  Server utilization     : " << results.server_utilization << endl;
    cout << "------------------------------------------------------------" << endl;
    cout << "Execution time: " << elapsed.count() << " seconds" << endl;
    cout << "============================================================" << endl;

    return 0;  // Return 0 to indicate success
}
