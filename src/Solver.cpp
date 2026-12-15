#include "Solver.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <vector>

Solver::Solver(const Instance& inst) : instance(inst) {}

Solution Solver::solve_greedy() {
    Solution sol;
    sol.total_cost = 0.0;
    sol.is_valid = true;

    int nb_customers = instance.get_nb_customers();
    int capacity_max = instance.get_vehicle_capacity();

    std::vector<int> is_delivered(nb_customers, 0);
    int nb_delivered_count = 0;

    while (nb_delivered_count < nb_customers) {
        std::vector<int> current_route;
        int current_load = 0;
        int current_pos = -1;
        bool truck_is_full_or_finished = false;

        while (!truck_is_full_or_finished) {
            int best_candidate = -1;
            double best_dist = std::numeric_limits<double>::max();

            for (int i = 0; i < nb_customers; ++i) {
                if (is_delivered[i] == 0) {
                    int demand = instance.get_customer(i).demand;
                    if (current_load + demand <= capacity_max) {
                        double d = instance.get_distance(current_pos, i);
                        if (d < best_dist) {
                            best_dist = d;
                            best_candidate = i;
                        }
                    }
                }
            }

            if (best_candidate != -1) {
                is_delivered[best_candidate] = 1;
                nb_delivered_count++;
                current_route.push_back(best_candidate);
                current_load += instance.get_customer(best_candidate).demand;
                sol.total_cost += best_dist;
                current_pos = best_candidate;
            } else {
                sol.total_cost += instance.get_distance(current_pos, -1);
                truck_is_full_or_finished = true;
            }
        }

        sol.routes.push_back(current_route);
        sol.loads.push_back(current_load);
    }

    return sol;
}

Solution Solver::solve() {
    Solution best_sol = solve_greedy();
    Solution current_sol = best_sol;

    int max_iterations = 800;
    int k_destroy = 5;

    for (int i = 0; i < max_iterations; ++i) {
        Solution temp_sol = current_sol;
        std::vector<int> orphans = destroy(temp_sol, k_destroy);
        repair(temp_sol, orphans);

        if (temp_sol.total_cost < current_sol.total_cost) {
            current_sol = temp_sol;
            if (current_sol.total_cost < best_sol.total_cost) {
                best_sol = current_sol;
            }
        }
    }

    return best_sol;
}

std::vector<int> Solver::destroy(Solution& sol, int k) {
    std::vector<int> removed_customers;
    int nb_removed = 0;
    int attempts = 0;

    if (sol.loads.size() != sol.routes.size()) {
        sol.loads.assign(sol.routes.size(), 0);
        for (size_t r = 0; r < sol.routes.size(); ++r) {
            for (int c : sol.routes[r]) {
                sol.loads[r] += instance.get_customer(c).demand;
            }
        }
    }

    while (nb_removed < k && attempts < 100) {
        attempts++;
        if (sol.routes.empty()) break;

        int r_idx = std::rand() % sol.routes.size();
        if (sol.routes[r_idx].empty()) {
            sol.routes.erase(sol.routes.begin() + r_idx);
            sol.loads.erase(sol.loads.begin() + r_idx);
            continue;
        }

        int c_idx = std::rand() % sol.routes[r_idx].size();
        int client_id = sol.routes[r_idx][c_idx];
        int demand = instance.get_customer(client_id).demand;

        sol.routes[r_idx].erase(sol.routes[r_idx].begin() + c_idx);
        sol.loads[r_idx] -= demand;

        removed_customers.push_back(client_id);
        nb_removed++;

        if (sol.routes[r_idx].empty()) {
            sol.routes.erase(sol.routes.begin() + r_idx);
            sol.loads.erase(sol.loads.begin() + r_idx);
        }
    }

    return removed_customers;
}

void Solver::repair(Solution& sol, const std::vector<int>& orphans) {
    if (sol.loads.size() != sol.routes.size()) {
        sol.loads.assign(sol.routes.size(), 0);
        for (size_t r = 0; r < sol.routes.size(); ++r) {
            for (int c : sol.routes[r]) {
                sol.loads[r] += instance.get_customer(c).demand;
            }
        }
    }

    for (int client_id : orphans) {
        int best_route_idx = -1;
        int best_pos_idx = -1;
        double best_increase = std::numeric_limits<double>::max();
        int demand = instance.get_customer(client_id).demand;

        for (size_t r = 0; r < sol.routes.size(); ++r) {
            if (sol.loads[r] + demand > instance.get_vehicle_capacity()) {
                continue;
            }

            const std::vector<int>& route = sol.routes[r];
            for (size_t pos = 0; pos <= route.size(); ++pos) {
                int prev_node = (pos == 0) ? -1 : route[pos - 1];
                int next_node = (pos == route.size()) ? -1 : route[pos];

                double increase = instance.get_distance(prev_node, client_id)
                                + instance.get_distance(client_id, next_node)
                                - instance.get_distance(prev_node, next_node);

                if (increase < best_increase) {
                    best_increase = increase;
                    best_route_idx = static_cast<int>(r);
                    best_pos_idx = static_cast<int>(pos);
                }
            }
        }

        if (best_route_idx != -1) {
            sol.routes[best_route_idx].insert(
                sol.routes[best_route_idx].begin() + best_pos_idx,
                client_id
            );
            sol.loads[best_route_idx] += demand;
        } else {
            sol.routes.push_back({client_id});
            sol.loads.push_back(demand);
        }
    }

    sol.total_cost = 0.0;
    for (const auto& route : sol.routes) {
        if (route.empty()) continue;
        int prev = -1;
        for (int c : route) {
            sol.total_cost += instance.get_distance(prev, c);
            prev = c;
        }
        sol.total_cost += instance.get_distance(prev, -1);
    }
}

void Solver::repair_regret(Solution& sol, const std::vector<int>& orphans) {
    if (sol.loads.size() != sol.routes.size()) {
        sol.loads.assign(sol.routes.size(), 0);
        for (size_t r = 0; r < sol.routes.size(); ++r) {
            for (int c : sol.routes[r]) {
                sol.loads[r] += instance.get_customer(c).demand;
            }
        }
    }

    int nb_orphans = static_cast<int>(orphans.size());
    std::vector<int> unassigned = orphans;

    for (int counter = 0; counter < nb_orphans; ++counter) {
        double max_regret_global = -1.0;
        int winner_client_id = -1;
        int winner_route_idx = -1;
        int winner_pos_idx = -1;
        int winner_index_unassigned = -1;

        for (size_t i = 0; i < unassigned.size(); ++i) {
            int client_id = unassigned[i];
            int demand = instance.get_customer(client_id).demand;

            int best_route_idx = -1;
            int best_pos_idx = -1;
            double best_increase = std::numeric_limits<double>::max();
            double second_best_increase = std::numeric_limits<double>::max();

            for (size_t r = 0; r < sol.routes.size(); ++r) {
                if (sol.loads[r] + demand > instance.get_vehicle_capacity()) {
                    continue;
                }

                for (size_t pos = 0; pos <= sol.routes[r].size(); ++pos) {
                    int prev_node = (pos == 0) ? -1 : sol.routes[r][pos - 1];
                    int next_node = (pos == sol.routes[r].size()) ? -1 : sol.routes[r][pos];

                    double increase = instance.get_distance(prev_node, client_id)
                                    + instance.get_distance(client_id, next_node)
                                    - instance.get_distance(prev_node, next_node);

                    if (increase < best_increase) {
                        second_best_increase = best_increase;
                        best_increase = increase;
                        best_route_idx = static_cast<int>(r);
                        best_pos_idx = static_cast<int>(pos);
                    } else if (increase < second_best_increase) {
                        second_best_increase = increase;
                    }
                }
            }

            double current_regret = -1.0;
            if (best_route_idx != -1) {
                if (second_best_increase == std::numeric_limits<double>::max()) {
                    current_regret = 1e9;
                } else {
                    current_regret = second_best_increase - best_increase;
                }
            }

            if (current_regret > max_regret_global) {
                max_regret_global = current_regret;
                winner_client_id = client_id;
                winner_route_idx = best_route_idx;
                winner_pos_idx = best_pos_idx;
                winner_index_unassigned = static_cast<int>(i);
            }
        }

        if (winner_route_idx != -1) {
            sol.routes[winner_route_idx].insert(
                sol.routes[winner_route_idx].begin() + winner_pos_idx,
                winner_client_id
            );
            sol.loads[winner_route_idx] += instance.get_customer(winner_client_id).demand;

            std::swap(unassigned[winner_index_unassigned], unassigned.back());
            unassigned.pop_back();
        } else if (!unassigned.empty()) {
            int best_fallback_idx = 0;
            double min_dist_to_depot = std::numeric_limits<double>::max();

            for (size_t i = 0; i < unassigned.size(); ++i) {
                double d = instance.get_distance(-1, unassigned[i]);
                if (d < min_dist_to_depot) {
                    min_dist_to_depot = d;
                    best_fallback_idx = static_cast<int>(i);
                }
            }

            int client_to_insert = unassigned[best_fallback_idx];
            sol.routes.push_back({client_to_insert});
            sol.loads.push_back(instance.get_customer(client_to_insert).demand);

            std::swap(unassigned[best_fallback_idx], unassigned.back());
            unassigned.pop_back();
        }
    }

    sol.total_cost = 0.0;
    for (const auto& route : sol.routes) {
        if (route.empty()) continue;
        int prev = -1;
        for (int c : route) {
            sol.total_cost += instance.get_distance(prev, c);
            prev = c;
        }
        sol.total_cost += instance.get_distance(prev, -1);
    }
}

Solution Solver::solve_regret() {
    Solution best_sol = solve_greedy();
    Solution current_sol = best_sol;

    int max_iterations = 800;
    int k_destroy = 5;

    for (int i = 0; i < max_iterations; ++i) {
        Solution temp_sol = current_sol;
        std::vector<int> orphans = destroy(temp_sol, k_destroy);
        repair_regret(temp_sol, orphans);

        if (temp_sol.total_cost < current_sol.total_cost) {
            current_sol = temp_sol;
            if (current_sol.total_cost < best_sol.total_cost) {
                best_sol = current_sol;
            }
        }
    }

    return best_sol;
}

Solution Solver::solve_sa(int k_destroy) {
    Solution best_sol = solve_greedy();
    Solution current_sol = best_sol;

    double T = 100.0;
    double alpha = 0.9995;
    double stopping_T = 0.01;
    int max_iterations = 5000;

    int i = 0;
    while (T > stopping_T && i < max_iterations) {
        i++;

        Solution temp_sol = current_sol;
        std::vector<int> orphans = destroy(temp_sol, k_destroy);
        repair_regret(temp_sol, orphans);

        double delta = temp_sol.total_cost - current_sol.total_cost;
        if (delta < 0.0) {
            current_sol = temp_sol;
            if (current_sol.total_cost < best_sol.total_cost) {
                best_sol = current_sol;
            }
        } else {
            double probability = std::exp(-delta / T);
            double random_val = static_cast<double>(std::rand()) / RAND_MAX;
            if (random_val < probability) {
                current_sol = temp_sol;
            }
        }

        T *= alpha;
    }

    return best_sol;
}

bool Solver::check_validity(const std::vector<int>& route) {
    double current_time = 0.0;
    int prev_node = -1;

    for (int cust_idx : route) {
        const auto& cust = instance.get_customer(cust_idx);
        double travel_time = instance.get_travel_time(prev_node, cust_idx);
        double arrival = travel_time + current_time;

        if (arrival > cust.due_date) {
            return false;
        }

        double start = std::max(arrival, static_cast<double>(cust.ready_time));
        current_time = start + cust.service_time;
        prev_node = cust_idx;
    }

    double return_travel = instance.get_travel_time(prev_node, -1);
    return (current_time + return_travel) <= instance.get_depot().due_date;
}