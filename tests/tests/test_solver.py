import math
import sys
from pathlib import Path

# Allow running pytest locally without setting PYTHONPATH
ROOT = Path(__file__).resolve().parent.parent
for candidate in (ROOT / "build", ROOT / "build" / "Release"):
    if candidate.exists() and str(candidate) not in sys.path:
        sys.path.insert(0, str(candidate))

import vrp_solver  # noqa: E402


def verify_cvrp_solution(inst, sol):
    nb_customers = inst.get_nb_customers()
    capacity = inst.get_vehicle_capacity()

    visited = []
    recomputed_cost = 0.0

    for route in sol.routes:
        assert len(route) > 0, "Empty route returned"
        load = 0
        prev = -1
        for cust_id in route:
            visited.append(cust_id)
            load += inst.get_customer(cust_id).demand
            recomputed_cost += inst.get_distance(prev, cust_id)
            prev = cust_id
        recomputed_cost += inst.get_distance(prev, -1)
        assert load <= capacity, f"Capacity exceeded: {load} > {capacity}"

    assert sorted(visited) == list(range(nb_customers)), "Not all customers delivered exactly once"
    assert math.isclose(sol.total_cost, recomputed_cost, rel_tol=1e-6), (
        f"Cost mismatch: {sol.total_cost} vs {recomputed_cost}"
    )


def verify_vrptw_solution(inst, sol):
    verify_cvrp_solution(inst, sol)
    depot = inst.get_depot()

    for route in sol.routes:
        current_time = 0.0
        prev = -1
        for cust_id in route:
            cust = inst.get_customer(cust_id)
            arrival = current_time + inst.get_travel_time(prev, cust_id)
            assert arrival <= cust.due_date + 1e-6, (
                f"Time window violated for customer {cust_id}: {arrival} > {cust.due_date}"
            )
            start = max(arrival, float(cust.ready_time))
            current_time = start + cust.service_time
            prev = cust_id

        return_time = current_time + inst.get_travel_time(prev, -1)
        assert return_time <= depot.due_date + 1e-6, (
            f"Depot closing time violated: {return_time} > {depot.due_date}"
        )


def test_cvrp_greedy_and_sa_feasibility():
    inst = vrp_solver.Instance(nb_clients=30, capacity=50, with_tw=False, seed=42)
    solver = vrp_solver.Solver(inst)

    sol_greedy = solver.solve_greedy()
    sol_sa = solver.solve_sa(k_destroy=10)

    verify_cvrp_solution(inst, sol_greedy)
    verify_cvrp_solution(inst, sol_sa)
    assert sol_sa.total_cost <= sol_greedy.total_cost + 1e-6


def test_cvrp_lns_regret_feasibility():
    inst = vrp_solver.Instance(nb_clients=25, capacity=40, with_tw=False, seed=7)
    solver = vrp_solver.Solver(inst)

    sol_lns = solver.solve()
    sol_regret = solver.solve_regret()

    verify_cvrp_solution(inst, sol_lns)
    verify_cvrp_solution(inst, sol_regret)


def test_vrptw_greedy_and_sa_feasibility():
    inst = vrp_solver.Instance(nb_clients=25, capacity=60, with_tw=True, seed=42)
    inst.set_speed(1.0)
    solver = vrp_solver.Solver(inst)

    sol_greedy = solver.solve_greedy_tw()
    sol_sa = solver.solve_sa_tw(k_destroy=8)

    assert sol_greedy.is_valid
    assert sol_sa.is_valid
    verify_vrptw_solution(inst, sol_greedy)
    verify_vrptw_solution(inst, sol_sa)
    assert sol_sa.total_cost <= sol_greedy.total_cost + 1e-6