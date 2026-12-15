#ifndef SOLVER_H
#define SOLVER_H

#include "Instance.h"
#include <vector>
#include <limits>
#include <algorithm>
#include <iostream>


struct Solution {
    std::vector<std::vector<int>> routes;
    std::vector<int> loads; 
    double total_cost = 0.0;
    bool is_valid = false;
};

class Solver {
public:
    Solver(const Instance& inst);
    // VRP
    Solution solve_greedy();
    Solution solve();
    Solution solve_regret();
    Solution solve_sa(int k_destroy = 15);

    // VRPTW
    Solution solve_greedy_tw();
    Solution solve_sa_tw(int k_destroy = 15);
private:
    const Instance& instance;

    std::vector<int> destroy(Solution& sol, int k);
    void repair(Solution& sol, const std::vector<int>& orphans);
    void repair_regret(Solution& sol, const std::vector<int>& orphans);
    bool check_validity(const std::vector<int>& route) ;

    // VRPTW
    void repair_regret_tw(Solution& sol, const std::vector<int>& orphans);
};

#endif 