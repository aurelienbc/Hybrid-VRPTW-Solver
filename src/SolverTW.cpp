#include "Solver.h"
#include <vector>
#include <limits>
#include <iostream>

// Implémentation de la version Time Windows
Solution Solver::solve_greedy_tw() {
    Solution sol;
    sol.total_cost = 0.0;
    sol.is_valid = true; // On suppose valide tant que check_validity fait le job

    int nb_customers = instance.get_nb_customers();
    int capacity_max = instance.get_vehicle_capacity();

    std::vector<int> is_delivered(nb_customers, 0);
    int nb_delivered_count = 0;

    while (nb_delivered_count < nb_customers) {
        
        std::vector<int> current_route;
        int current_load = 0;
        int current_pos = -1; // On part du Dépôt (-1)
        bool truck_is_full_or_finished = false;

        // Boucle de construction d'une route
        while (!truck_is_full_or_finished) {
            
            int best_candidate = -1;
            double best_dist = std::numeric_limits<double>::max();

            for (int i = 0; i < nb_customers; ++i) {
                if (is_delivered[i] == 0) {
                    
                    // 1. Check Capacité
                    int demand = instance.get_customer(i).demand;
                    if (current_load + demand <= capacity_max) {
                        
                        // 2. Calcul Distance
                        double d = instance.get_distance(current_pos, i);
                        
                        // Optimisation : Si c'est déjà plus loin que le best actuel, on zappe
                        if (d < best_dist) {

                            // 3. CHECK TIME WINDOWS (C'est ICI que ça change)
                            // On simule l'ajout pour voir si ça casse les horaires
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
                // Aucun candidat valide trouvé (soit plus de capacité, soit horaires impossibles)
                
                // On rentre au dépôt
                double return_cost = instance.get_distance(current_pos, -1);
                sol.total_cost += return_cost;

                truck_is_full_or_finished = true;
            }
        }

        sol.routes.push_back(current_route);
        sol.loads.push_back(current_load); 
    }

    return sol;
}

Solution Solver::solve_sa_tw(int k_destroy) {

    // 1. Initialisation avec le Greedy TW (pour partir d'une solution valide)
    Solution best_sol = solve_greedy_tw(); 
    Solution current_sol = best_sol;

    // --- PARAMÈTRES ---
    double T = 100.0;
    double alpha = 0.9995;
    double stopping_T = 0.01;
    int max_iterations = 5000;
    
    int i = 0;
    while (T > stopping_T && i < max_iterations) {
        i++;
        
        Solution temp_sol = current_sol;

        // A. DESTROY (La version sans TW fonctionne toujours)
        std::vector<int> orphans = destroy(temp_sol, k_destroy);

        // B. REPAIR TW (C'est ici qu'on vérifie les horaires)
        repair_regret_tw(temp_sol, orphans); 

        // C. ÉVALUATION (Critère d'acceptation standard)
        // Note: Si repair_regret_tw n'a pas réussi à tout insérer, temp_sol peut être incomplète/invalide
        // on pourrait ajouter une pénalité ici, mais restons simples.
        
        double delta = temp_sol.total_cost - current_sol.total_cost;

        if (delta < 0) {
            current_sol = temp_sol;
            if (current_sol.total_cost < best_sol.total_cost) {
                best_sol = current_sol;
            }
        }
        else {
            double probability = std::exp(-delta / T);
            double random_val = (double)std::rand() / RAND_MAX;

            if (random_val < probability) {
                current_sol = temp_sol;
            }
        }

        T *= alpha;
    }
    
    return best_sol;
}


void Solver::repair_regret_tw(Solution& sol, const std::vector<int>& orphans) {

    // Initialisation des loads si nécessaire
    if (sol.loads.empty()) {
        sol.loads.assign(sol.routes.size(), 0);
        for(size_t r=0; r<sol.routes.size(); ++r) {
            sol.loads[r] = 0; // Reset
            for(int c : sol.routes[r]) sol.loads[r] += instance.get_customer(c).demand;
        }
    }

    int counter = 0;
    int nb_orphans = orphans.size();
    std::vector<int> unassigned = orphans;
    
    while(counter < nb_orphans){

        double max_regret_global = -1;
        int winner_client_id = -1;
        int winner_route_idx = -1;     
        int winner_pos_idx = -1;
        int winner_index_unassigned = -1; 

        for (int i = 0; i < unassigned.size(); i++) {
            
            int client_id = unassigned[i];
            
            int best_route_idx = -1;
            int best_pos_idx = -1;
            double best_increase = std::numeric_limits<double>::max();
            double second_best_increase = std::numeric_limits<double>::max();

            for (int r = 0; r < sol.routes.size(); ++r) {
                
                // Filtre Capacité (Rapide)
                if (sol.loads[r] + instance.get_customer(client_id).demand > instance.get_vehicle_capacity()) {
                    continue; 
                }
                
                for (int pos = 0; pos <= sol.routes[r].size(); ++pos) {
                    
                    // --- INTEGRATION CHECK_VALIDITY ---
                    // Avant de calculer le coût, on vérifie si c'est physiquement possible
                    // On simule la route temporaire
                    std::vector<int> test_route = sol.routes[r];
                    test_route.insert(test_route.begin() + pos, client_id);

                    if (!check_validity(test_route)) {
                        continue; // Insertion impossible temporellement -> On zappe
                    }


                    // Si valide, on calcule le coût (distance)
                    int prev_node = (pos == 0) ? -1 : sol.routes[r][pos - 1];
                    int next_node = (pos == sol.routes[r].size()) ? -1 : sol.routes[r][pos];
                    
                    double increase = instance.get_distance(prev_node, client_id) + 
                                      instance.get_distance(client_id, next_node) - 
                                      instance.get_distance(prev_node, next_node);

                    if (increase < best_increase) {
                        second_best_increase = best_increase; 
                        best_increase = increase;
                        best_route_idx = r;
                        best_pos_idx = pos;
                    } else if (increase < second_best_increase) {
                        second_best_increase = increase;
                    }
                }
            }

            // Calcul du Regret
            double current_regret = -1;
            if (best_route_idx != -1) {
                if (second_best_increase == std::numeric_limits<double>::max()) {
                     current_regret = 1e9; // Très fort regret si une seule place dispo
                } else {
                     current_regret = second_best_increase - best_increase;
                }
            }

            // Mise à jour du vainqueur global
            if (current_regret > max_regret_global) {
                max_regret_global = current_regret;
                winner_client_id = client_id;
                winner_route_idx = best_route_idx;     
                winner_pos_idx = best_pos_idx;
                winner_index_unassigned = i;
            }
        }

        // Insertion du vainqueur
        if (winner_route_idx != -1) {
            sol.routes[winner_route_idx].insert(
                sol.routes[winner_route_idx].begin() + winner_pos_idx, 
                winner_client_id
            );
            sol.loads[winner_route_idx] += instance.get_customer(winner_client_id).demand;
            sol.total_cost += instance.get_distance(0,0); // Astuce: Update le cout incremenetalement serait mieux mais recalcul global ok
            
            std::swap(unassigned[winner_index_unassigned], unassigned.back());
            unassigned.pop_back();
        } 
        else {
            // Panic Mode : Création nouvelle route
            if (!unassigned.empty()) {
                // On prend le plus proche du dépôt par défaut ou aléatoire
                int client_to_insert = unassigned.back();
                
                // Petit check de sécurité (est-ce que ce client seul est valide ?)
                std::vector<int> new_route_check = {client_to_insert};
                if (check_validity(new_route_check)) {
                     sol.routes.push_back(new_route_check);
                     sol.loads.push_back(instance.get_customer(client_to_insert).demand);
                } else {
                    // Si même seul il passe pas, c'est que l'instance est dure ou le client impossible
                    // On l'ignore ou on le laisse en "non livré" (TODO: Gérer penalité)
                    std::cout << "ALERTE: Client " << client_to_insert << " impossible a livrer meme seul !" << std::endl;
                }

                unassigned.pop_back();
            }
        }
        counter++;
    }
    
    // Recalcul final du coût total
    sol.total_cost = 0;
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