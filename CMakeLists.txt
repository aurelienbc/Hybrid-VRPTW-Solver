cmake_minimum_required(VERSION 3.10)
project(vrp_solver_project)

set(CMAKE_CXX_STANDARD 17)

set(PYBIND11_FINDPYTHON ON)

# --- Récupération de Pybind11 ---
include(FetchContent)
FetchContent_Declare(
  pybind11
  GIT_REPOSITORY https://github.com/pybind/pybind11.git
  GIT_TAG        v2.11.1
)
FetchContent_MakeAvailable(pybind11)

# --- Création du Module ---
# C'EST ICI LA MODIFICATION : On ajoute SolverTW.cpp
pybind11_add_module(vrp_solver 
    bindings.cpp
    Instance.cpp 
    Solver.cpp
    SolverTW.cpp
)

# --- Options de compilation ---
if(MSVC)
    target_compile_options(vrp_solver PRIVATE /O2 /fp:fast)
else()
    target_compile_options(vrp_solver PRIVATE -O3 -march=native)
endif()