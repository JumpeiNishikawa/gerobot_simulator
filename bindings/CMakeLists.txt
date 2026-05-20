find_package(pybind11 CONFIG QUIET)
if(NOT pybind11_FOUND)
    include(FetchContent)
    FetchContent_Declare(
        pybind11
        GIT_REPOSITORY https://github.com/pybind/pybind11.git
        GIT_TAG v2.12.0
    )
    FetchContent_MakeAvailable(pybind11)
endif()

pybind11_add_module(carsick_core_py pybind_module.cpp)
target_link_libraries(carsick_core_py PRIVATE carsick_core_lib)
set_target_properties(carsick_core_py PROPERTIES OUTPUT_NAME carsick_core)
