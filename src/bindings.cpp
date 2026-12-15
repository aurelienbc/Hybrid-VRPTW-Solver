#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
#include "Instance.h"
#include "Solver.h"

namespace py = pybind11;

PYBIND11_MODULE(vrp_solver, m) {
    m.doc() = "VRP Solver Module C++";

    // --- 1. Customer / Node ---
    py::class_<Node>(m, "Customer")
        .def_readonly("id", &Node::id)
        .def_readonly("x", &Node::x)
        .def_readonly("y", &Node::y)
        .def_readonly("demand", &Node::demand)
        // Attributs TW :
        .def_readonly("ready_time", &Node::ready_time)
        .def_readonly("due_date", &Node::due_date)
        .def_readonly("service_time", &Node::service_time);

    // --- 2. Solution ---
    py::class_<Solution>(m, "Solution")
        .def_readwrite("total_cost", &Solution::total_cost)
        .def_readwrite("routes", &Solution::routes)
        .def_readwrite("loads", &Solution::loads)
        .def_readwrite("is_valid", &Solution::is_valid); // Ajout utile pour le debug

    // --- 3. Instance ---
    py::class_<Instance>(m, "Instance")
        .def(py::init<int, int, bool>(), py::arg("nb_clients"), py::arg("capacity"), py::arg("with_tw") = false)
        
        // Getters de base
        .def("get_nb_customers", &Instance::get_nb_customers)
        .def("get_customer", &Instance::get_customer, py::return_value_policy::reference_internal)
        
        // --- AJOUTS NECESSAIRES POUR TW & VISU ---
        .def("get_depot", &Instance::get_depot, py::return_value_policy::reference_internal)
        .def("get_vehicle_capacity", &Instance::get_vehicle_capacity)
        .def("set_speed", &Instance::set_speed)     
        .def("get_travel_time", &Instance::get_travel_time); // Utile pour debugger les temps

    // --- 4. Solver ---
    py::class_<Solver>(m, "Solver")
        .def(py::init<const Instance&>())
        
        // Méthodes VRP
        .def("solve_greedy", &Solver::solve_greedy)
        .def("solve", &Solver::solve) 
        .def("solve_regret", &Solver::solve_regret)
        .def("solve_sa", &Solver::solve_sa, py::arg("k_destroy") = 15)
        
        // Méthodes VRPTW
        .def("solve_greedy_tw", &Solver::solve_greedy_tw)
        .def("solve_sa_tw", &Solver::solve_sa_tw, py::arg("k_destroy") = 15);
}