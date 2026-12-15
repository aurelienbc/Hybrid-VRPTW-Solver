# Hybrid CVRP & VRPTW Solver (C++17 / Python)

[![CI](https://github.com/aurelienbc/Hybrid-VRPTW-Solver/actions/workflows/ci.yml/badge.svg)](https://github.com/aurelienbc/Hybrid-VRPTW-Solver/actions/workflows/ci.yml)
![C++17](https://img.shields.io/badge/Core-C%2B%2B17-blue.svg)
![Python](https://img.shields.io/badge/Bindings-pybind11%20%7C%20Python%203-yellow.svg)
![CMake](https://img.shields.io/badge/Build-CMake-064F8C.svg)

A high-performance **C++17** optimization engine exposed to **Python** via `pybind11` for solving two classic routing problems:

* **CVRP** (*Capacitated Vehicle Routing Problem*): vehicle capacity constraints.
* **VRPTW** (*Vehicle Routing Problem with Time Windows*): capacity, service duration, and strict arrival time windows.

The solver combines a **greedy constructive heuristic**, **Large Neighborhood Search (LNS)** destroy/regret-2 repair operators, and **Simulated Annealing (SA)** acceptance criteria, benchmarked against **Google OR-Tools** and **CP-SAT**.

---

## Architecture

```text
Python (benchmarks, validation, visualization)
        │
        ▼  pybind11 zero-overhead bindings (src/bindings.cpp)
C++17 Core Engine (src/Instance.*, src/Solver.*, src/SolverTW.cpp)
  ├── Greedy constructive initializer (CVRP & VRPTW)
  ├── Random destroy + Regret-2 insertion repair
  └── Simulated Annealing metaheuristic (Boltzmann acceptance)
```

---

## Benchmarks vs. Google OR-Tools & CP-SAT

All benchmarks below come directly from [`notebooks/demo.ipynb`](notebooks/demo.ipynb), comparing the compiled C++17 engine against **Google OR-Tools Routing** and **Google CP-SAT** (exact solver).

### 1. CVRP (50 Customers, Capacity = 100)

| Method | Total Cost | Runtime (s) | Gap vs. OR-Tools |
| :--- | :---: | :---: | :---: |
| Greedy (C++) | 861.09 | < 0.01 | +26.33% |
| **Hybrid SA (C++)** | **673.82** | **1.32** | **-1.15% (~3.8x faster)** |
| Google OR-Tools | 681.63 | 5.00 | Baseline |

* **Optimality check (20 customers, CVRP):** reaches **+0.00% gap** vs. CP-SAT exact optimum (`410.70` in `0.29s` vs. `410.69` in `4.02s`).

![CVRP Benchmark](assets/cvrp_benchmark.png)

### 2. VRPTW (Time Windows)

| Benchmark | Method | Total Cost | Runtime (s) | Gap |
| :--- | :--- | :---: | :---: | :---: |
| **vs. OR-Tools** | Greedy TW (C++) | 1491.37 | < 0.01 | +87.11% |
| **vs. OR-Tools** | **Hybrid SA TW (C++)** | **805.70** | **2.09** | **+1.08% (~3.8x faster)** |
| **vs. OR-Tools** | Google OR-Tools | 797.07 | 8.00 | Baseline |
| **100 Customers vs. CP-SAT** | **Hybrid SA TW (5-start)** | **1735.45** | 123.45 | **+2.89% vs. Optimal (1686.65)** |

![VRPTW Benchmark](assets/vrptw_benchmark.png)

---

## Project Structure

```text
├── .github/workflows/ci.yml   # Automated Linux build & pytest suite
├── assets/                    # Benchmark charts
├── notebooks/demo.ipynb       # Benchmarks, CP-SAT optimality proofs & visualizations
├── src/
│   ├── Instance.h / .cpp      # Problem generator & distance/travel-time model
│   ├── Solver.h / .cpp        # CVRP Greedy, LNS, Regret-2 & Simulated Annealing
│   ├── SolverTW.cpp           # VRPTW Greedy, feasibility check & Regret-2 SA
│   └── bindings.cpp           # pybind11 Python module definition
├── tests/test_solver.py       # Automated feasibility & regression tests
└── CMakeLists.txt             # C++17 / pybind11 build configuration
```

---

## Build & Usage

### Prerequisites
* C++17 compiler (`g++`, `clang++`, or MSVC)
* CMake >= 3.15
* Python 3.9+

### Compile the C++ Extension

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
```

### Quick Start (Python)

```python
import sys
sys.path.extend(["./build", "./build/Release"])

import vrp_solver

# Deterministic CVRP instance (50 customers, capacity 100)
inst = vrp_solver.Instance(nb_clients=50, capacity=100, with_tw=False, seed=42)
solver = vrp_solver.Solver(inst)

sol = solver.solve_sa(k_destroy=15)
print(f"Total cost: {sol.total_cost:.2f} | Routes: {len(sol.routes)}")
```

### Run Automated Tests

```bash
pip install pytest
PYTHONPATH=build pytest -v
```