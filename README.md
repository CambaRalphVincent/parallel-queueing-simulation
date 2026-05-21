# Parallel Queueing Simulation: Python vs C++

A comparative study of parallel programming performance using **Python (multiprocessing)** and **C++ (OpenMP)** for simulating an M/M/1 queueing system.

This project was developed as part of a research paper for **CS 321, CS 324, and CSE 401** at Batangas State University - The National Engineering University.

---

## Overview

Queueing systems are widely used to model real-world scenarios such as customer service lines, network packet routing, and job scheduling. Large-scale simulations of these systems can be slow when run on a single processor, so this project explores how two different programming languages and parallel frameworks compare when used to speed up the work.

The simulation models an **M/M/1 queueing system** (one server, random arrivals, random service times) and uses **replication-based parallelism**: multiple independent simulations run in parallel, and their results are averaged.

---

## Key Findings

Based on benchmark runs on an Intel-class processor with 16 logical cores:

- **C++ is consistently 20-28x faster than Python** across all worker counts.
- **C++ with OpenMP scales more efficiently than Python with multiprocessing.** At 8 threads, C++ achieves about 5.5x speedup while Python reaches only about 4x.
- **Both implementations show diminishing returns** as more workers are added, but the drop in efficiency is much steeper in Python.

![Comparison Chart](results/comparison_chart.png)

---

## Project Structure

```
parallel-queueing-simulation/
├── python/
│   ├── mm1_sequential.py       # Single-threaded baseline simulation
│   ├── mm1_parallel.py         # Parallel simulation using multiprocessing
│   ├── run_benchmark.py        # Automated benchmark (5 trials per config)
│   └── generate_chart.py       # Generates the comparison chart from CSVs
├── cpp/
│   ├── mm1_sequential.cpp      # Single-threaded baseline simulation
│   ├── mm1_parallel.cpp        # Parallel simulation using OpenMP
│   └── run_benchmark.cpp       # Automated benchmark (5 trials per config)
├── results/
│   ├── python_results.csv      # Raw benchmark data from Python
│   ├── cpp_results.csv         # Raw benchmark data from C++
│   └── comparison_chart.png    # Side-by-side performance chart
└── README.md
```

---

## Requirements

### For Python
- Python 3.10 or later
- matplotlib (for generating charts)

Install matplotlib with:
```
pip install matplotlib
```

### For C++
- A C++ compiler with OpenMP support (GCC 9.0+ recommended)
- On Windows, [MSYS2](https://www.msys2.org/) with the `mingw-w64-ucrt-x86_64-gcc` package was used for this project

Verify your installation:
```
g++ --version
g++ -fopenmp --version
```

---

## How to Run

### Run the Python Simulations

Navigate to the `python` folder:
```
cd python
```

Run the single-threaded version:
```
python mm1_sequential.py
```

Run the parallel version (tests 1, 2, 4, and 8 workers):
```
python mm1_parallel.py
```

Run the full benchmark (5 trials per configuration, saves to CSV):
```
python run_benchmark.py
```

### Run the C++ Simulations

Navigate to the `cpp` folder:
```
cd cpp
```

Compile and run the single-threaded version:
```
g++ -O2 -o mm1_sequential.exe mm1_sequential.cpp
./mm1_sequential.exe
```

Compile and run the parallel version (note the `-fopenmp` flag):
```
g++ -O2 -fopenmp -o mm1_parallel.exe mm1_parallel.cpp
./mm1_parallel.exe
```

Compile and run the full benchmark:
```
g++ -O2 -fopenmp -o run_benchmark.exe run_benchmark.cpp
./run_benchmark.exe
```

### Generate the Comparison Chart

After running both benchmarks, navigate back to the `python` folder and run:
```
python generate_chart.py
```

The chart will be saved to `results/comparison_chart.png`.

---

## Simulation Parameters

All benchmarks use the following parameters:

| Parameter | Value |
|---|---|
| Queueing model | M/M/1 (single server) |
| Arrival rate (lambda) | 5.0 |
| Service rate (mu) | 8.0 |
| Customers per replication | 1,000,000 |
| Replications per trial | 8 |
| Trials per configuration | 5 |
| Worker counts tested | 1, 2, 4, 8 |

Expected server utilization: 5.0 / 8.0 = **0.625**

---

## Methodology

### Replication-Based Parallelism

Instead of trying to split a single simulation across multiple cores (which is difficult due to event dependencies), this project runs **multiple complete simulations in parallel**, each with a different random seed. This approach is standard in simulation research and provides naturally parallel workloads.

### Reproducibility

Each replication uses a fixed seed (1, 2, 3, ..., 8) to ensure results are reproducible. The Python `random.Random` and C++ `std::mt19937` generators produce slightly different number sequences, so the absolute simulation outputs differ marginally between the two languages, but the statistical averages converge to the same expected values.

### Performance Metrics

- **Execution time**: total wall-clock time to complete all replications
- **Speedup**: baseline (1 worker) time divided by current time
- **Efficiency**: speedup divided by number of workers (1.0 = perfect)
- **Standard deviation**: measured across 5 trials to assess reliability

---

## Authors

**Developer:** Ralph Vincent A. Camba

**Group Members:**
- Ralph Vincent Camba
- Lenard Andrei Panganiban
- Brylle Julian Fajutnao
- Chester King Calog
- David Kalel Sta. Teresa
- Erix Steven Crisostomo
- Justin Miguel Antenor
- John Klaine Mercado
- Nigel Hans Nunez
- Paul Raimiel Gonda
- Richard Crue Torres

**Course:** CS 321 / CS 324 / CSE 401  
**Instructor:** Maurice Oliver Y. Dela Cruz  
**Institution:** Batangas State University - The National Engineering University  
**Date:** May 2026

---

