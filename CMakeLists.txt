cmake_minimum_required(VERSION 3.15)
project(vrp_solver_project)

set(CMAKE_CXX_STANDARD 17)
set(PYBIND11_FINDPYTHON ON)

include(FetchContent)
FetchContent_Declare(
  pybind11
  GIT_REPOSITORY https://github.com/pybind/pybind11.git
  GIT_TAG        v2.13.6
)
FetchContent_MakeAvailable(pybind11)

pybind11_add_module(vrp_solver
    src/bindings.cpp
    src/Instance.cpp
    src/Solver.cpp
    src/SolverTW.cpp
)

target_include_directories(vrp_solver PRIVATE src)

if(MSVC)
    target_compile_options(vrp_solver PRIVATE /O2 /fp:fast)
else()
    target_compile_options(vrp_solver PRIVATE -O3)
endif()