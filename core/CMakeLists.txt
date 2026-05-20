add_library(carsick_core_lib STATIC
    src/features.cpp
    src/model.cpp
    src/signal_generator.cpp
    src/simulator.cpp
    src/csv.cpp
)

target_include_directories(carsick_core_lib PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

if(BUILD_TESTS)
    include(FetchContent)
    FetchContent_Declare(
        Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2.git
        GIT_TAG v3.5.2
    )
    FetchContent_MakeAvailable(Catch2)

    add_executable(carsick_tests
        tests/test_features.cpp
        tests/test_model.cpp
        tests/test_signal_generator.cpp
        tests/test_simulator.cpp
    )
    target_link_libraries(carsick_tests PRIVATE carsick_core_lib Catch2::Catch2WithMain)

    include(CTest)
    include(Catch)
    catch_discover_tests(carsick_tests)
endif()
