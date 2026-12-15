#include "Instance.h"
#include <cmath>
#include <cstdlib> 
#include <ctime> 
#include <iostream>
#include <algorithm> 

Instance::Instance(int nb_clients, int capacity, bool with_tw) 
    : vehicle_capacity(capacity), average_speed(1.0) 
{
    std::srand(std::time(0));

    // Dépôt 
    depot.id = -1;
    depot.x = 50;
    depot.y = 50;
    depot.demand = 0;
    depot.ready_time = 0;
    depot.due_date = 1000; // Horizon de temps global
    depot.service_time = 0;

    // Génération Clients
    for (int i = 0; i < nb_clients; ++i) {
        Node client;
        client.id = i;
        client.x = std::rand() % 101;
        client.y = std::rand() % 101;
        client.demand = 1 + (std::rand() % 10);
        client.service_time = 10; 

        if (with_tw) {
            // VRPTW
            double dist_depot = std::hypot(client.x - depot.x, client.y - depot.y);
            
            int min_start = (int)dist_depot; 
            int max_start = 900; 

            // Évite le crash si le client est trop loin
            if (min_start >= max_start) {
                min_start = max_start - 1; 
            }

            int range = max_start - min_start + 1;
            int start = min_start + (std::rand() % range);
            
            int width = 60 + (std::rand() % 61);

            client.ready_time = start;
            client.due_date = std::min(start + width, 1000); 
        } 
        else {
            // MODE CVRP
            client.ready_time = 0;
            client.due_date = 1000;
        }

        customers.push_back(client);
    }
    
    std::cout << "Instance generee : " << nb_clients << " clients." 
              << (with_tw ? " [Mode TW]" : " [Mode VRP]") << std::endl;
}

