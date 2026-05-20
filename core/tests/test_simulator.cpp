#include <catch2/catch_test_macros.hpp>
#include "carsick/simulator.hpp"

using namespace carsick;

TEST_CASE("simulateScenario returns correct length", "[simulator]") {
    ScenarioConfig c;
    c.type = ScenarioType::Stationary;
    c.duration_sec = 5.0;
    c.dt_sec = 0.05;

    CarsickParams p;
    auto outputs = simulateScenario(c, p);
    REQUIRE(outputs.size() == 100);
}

TEST_CASE("simulateScenario stationary keeps sickness low", "[simulator]") {
    ScenarioConfig c;
    c.type = ScenarioType::Stationary;
    c.duration_sec = 10.0;
    c.dt_sec = 0.05;

    CarsickParams p;
    auto outputs = simulateScenario(c, p);

    for (const auto& o : outputs) {
        REQUIRE(o.sickness < 5.0);
    }
}

TEST_CASE("simulateScenario SuddenBrake raises sickness", "[simulator]") {
    ScenarioConfig c;
    c.type = ScenarioType::SuddenBrake;
    c.duration_sec = 10.0;
    c.dt_sec = 0.05;

    CarsickParams p;
    auto outputs = simulateScenario(c, p);

    double max_sickness = 0.0;
    for (const auto& o : outputs) {
        if (o.sickness > max_sickness) max_sickness = o.sickness;
    }
    REQUIRE(max_sickness > 1.0);
}

TEST_CASE("simulateSamples works with custom samples", "[simulator]") {
    std::vector<SensorSample> samples;
    for (int i = 0; i < 100; ++i) {
        SensorSample s;
        s.t_sec = i * 0.05;
        s.az = 1.0;
        samples.push_back(s);
    }

    CarsickParams p;
    auto outputs = simulateSamples(samples, p);
    REQUIRE(outputs.size() == 100);
}
