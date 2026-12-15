#include "Solver.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <vector>

Solution Solver::solve_greedy_tw() {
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
                            std::vector<int> test_route = current_route;
                            test_route.push_back(i);
                            if (check_validity(test_route)) {
                                best_dist = d;
                                best_candidate = i;
                            }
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
                if (current_route.empty()) {
                    sol.is_valid = false;
                    return sol;
                }
                sol.total_cost += instance.get_distance(current_pos, -1);
                truck_is_full_or_finished = true;
            }
        }

        sol.routes.push_back(current_route);
        sol.loads.push_back(current_load);
    }

    return sol;
}

Solution Solver::solve_sa_tw(int k_destroy) {
    Solution best_sol = solve_greedy_tw();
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
        repair_regret_tw(temp_sol, orphans);

        if (!temp_sol.is_valid) {
            T *= alpha;
            continue;
        }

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

void Solver::repair_regret_tw(Solution& sol, const std::vector<int>& orphans) {
    if (sol.loads.size() != sol.routes.size()) {
        sol.loads.assign(sol.routes.size(), 0);
        for (size_t r = 0; r < sol.routes.size(); ++r) {
            for (int c : sol.routes[r]) {
                sol.loads[r] += instance.get_customer(c).demand;
            }
        }
    }

    sol.is_valid = true;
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
                    std::vector<int> test_route = sol.routes[r];
                    test_route.insert(test_route.begin() + pos, client_id);

                    if (!check_validity(test_route)) {
                        continue;
                    }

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
            int client_to_insert = unassigned.back();
            std::vector<int> new_route = {client_to_insert};
            if (check_validity(new_route)) {
                sol.routes.push_back(new_route);
                sol.loads.push_back(instance.get_customer(client_to_insert).demand);
            } else {
                sol.is_valid = false;
            }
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