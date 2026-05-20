cmake_minimum_required(VERSION 3.16)
project(carsick-simulator LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(BUILD_TESTS "Build C++ tests" ON)
option(BUILD_PYTHON "Build pybind11 Python module" ON)

add_subdirectory(core)

if(BUILD_PYTHON)
    add_subdirectory(bindings)
endif()
