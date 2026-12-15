#include "Instance.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <ctime>

Instance::Instance(int nb_clients, int capacity, bool with_tw, int seed)
    : vehicle_capacity(capacity), average_speed(1.0)
{
    if (seed >= 0) {
        std::srand(static_cast<unsigned int>(seed));
    } else {
        std::srand(static_cast<unsigned int>(std::time(nullptr)));
    }

    // Depot
    depot.id = -1;
    depot.x = 50.0;
    depot.y = 50.0;
    depot.demand = 0;
    depot.ready_time = 0;
    depot.due_date = 1000;
    depot.service_time = 0;

    // Customers
    customers.reserve(nb_clients);
    for (int i = 0; i < nb_clients; ++i) {
        Node client;
        client.id = i;
        client.x = std::rand() % 101;
        client.y = std::rand() % 101;
        client.demand = 1 + (std::rand() % 10);
        client.service_time = 10;

        if (with_tw) {
            double dist_depot = std::hypot(client.x - depot.x, client.y - depot.y);
            int min_start = static_cast<int>(std::ceil(dist_depot));
            int max_start = 900;

            if (min_start >= max_start) {
                min_start = max_start - 1;
            }

            int range = max_start - min_start + 1;
            int start = min_start + (std::rand() % range);
            int width = 60 + (std::rand() % 61);

            client.ready_time = start;
            client.due_date = std::min(start + width, 1000);
        } else {
            client.ready_time = 0;
            client.due_date = 1000;
        }

        customers.push_back(client);
    }
}