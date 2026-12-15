#pragma once
#include <vector>
#include <string>
#include <cmath>
#include <iostream>
#include <algorithm> 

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
    Instance(int nb_clients, int capacity, bool with_tw = false);

    const Node& get_depot() const { return depot; }
    const Node& get_customer(int i) const { return customers[i]; }
    int get_nb_customers() const { return customers.size(); }
    int get_vehicle_capacity() const { return vehicle_capacity; }

    double get_distance(int i, int j) const {
        double x1, y1;
        if (i == -1) { x1 = depot.x; y1 = depot.y; }
        else         { x1 = customers[i].x; y1 = customers[i].y; }

        double x2, y2;
        if (j == -1) { x2 = depot.x; y2 = depot.y; }
        else         { x2 = customers[j].x; y2 = customers[j].y; }

        return std::hypot(x1 - x2, y1 - y2);
    }

    // PARTIE VRPTW 
    void set_speed(double s) { average_speed = s; };

    double get_travel_time(int from, int to) const {
        return get_distance(from, to) / average_speed;
    }

private:
    int vehicle_capacity;
    Node depot;
    std::vector<Node> customers;
    double average_speed; 
};