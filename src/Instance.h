#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

struct Node {
    int id;
    double x;
    double y;
    int demand;
    int ready_time;
    int due_date;
    int service_time;
};

class Instance {
public:
    Instance(int nb_clients, int capacity, bool with_tw = false, int seed = -1);

    const Node& get_depot() const { return depot; }
    const Node& get_customer(int i) const { return customers[i]; }
    int get_nb_customers() const { return static_cast<int>(customers.size()); }
    int get_vehicle_capacity() const { return vehicle_capacity; }

    double get_distance(int i, int j) const {
        double x1 = (i == -1) ? depot.x : customers[i].x;
        double y1 = (i == -1) ? depot.y : customers[i].y;
        double x2 = (j == -1) ? depot.x : customers[j].x;
        double y2 = (j == -1) ? depot.y : customers[j].y;
        return std::hypot(x1 - x2, y1 - y2);
    }

    void set_speed(double s) { average_speed = s; }

    double get_travel_time(int from, int to) const {
        return get_distance(from, to) / average_speed;
    }

private:
    int vehicle_capacity;
    Node depot;
    std::vector<Node> customers;
    double average_speed;
};