#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
#include "Instance.h"
#include "Solver.h"

namespace py = pybind11;

PYBIND11_MODULE(vrp_solver, m) {
    m.doc() = "High-performance C++17 CVRP & VRPTW Solver exposed to Python via pybind11";

    py::class_<Node>(m, "Customer")
        .def_readonly("id", &Node::id)
        .def_readonly("x", &Node::x)
        .def_readonly("y", &Node::y)
        .def_readonly("demand", &Node::demand)
        .def_readonly("ready_time", &Node::ready_time)
        .def_readonly("due_date", &Node::due_date)
        .def_readonly("service_time", &Node::service_time);

    py::class_<Solution>(m, "Solution")
        .def_readwrite("total_cost", &Solution::total_cost)
        .def_readwrite("routes", &Solution::routes)
        .def_readwrite("loads", &Solution::loads)
        .def_readwrite("is_valid", &Solution::is_valid);

    py::class_<Instance>(m, "Instance")
        .def(py::init<int, int, bool, int>(),
             py::arg("nb_clients"),
             py::arg("capacity"),
             py::arg("with_tw") = false,
             py::arg("seed") = -1)
        .def("get_nb_customers", &Instance::get_nb_customers)
        .def("get_customer", &Instance::get_customer, py::return_value_policy::reference_internal)
        .def("get_depot", &Instance::get_depot, py::return_value_policy::reference_internal)
        .def("get_vehicle_capacity", &Instance::get_vehicle_capacity)
        .def("get_distance", &Instance::get_distance)
        .def("set_speed", &Instance::set_speed)
        .def("get_travel_time", &Instance::get_travel_time);

    py::class_<Solver>(m, "Solver")
        .def(py::init<const Instance&>())
        .def("solve_greedy", &Solver::solve_greedy)
        .def("solve", &Solver::solve)
        .def("solve_regret", &Solver::solve_regret)
        .def("solve_sa", &Solver::solve_sa, py::arg("k_destroy") = 15)
        .def("solve_greedy_tw", &Solver::solve_greedy_tw)
        .def("solve_sa_tw", &Solver::solve_sa_tw, py::arg("k_destroy") = 15);
}