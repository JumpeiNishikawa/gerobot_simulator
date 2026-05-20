#include <catch2/catch_test_macros.hpp>
#include "carsick/signal_generator.hpp"
#include <cmath>

using namespace carsick;

TEST_CASE("Stationary generates correct number of samples", "[signal]") {
    ScenarioConfig c;
    c.type = ScenarioType::Stationary;
    c.duration_sec = 10.0;
    c.dt_sec = 0.05;

    SignalGenerator gen(c);
    auto samples = gen.generate();
    REQUIRE(samples.size() == 200);
}

TEST_CASE("SuddenBrake contains negative ax pulse", "[signal]") {
    ScenarioConfig c;
    c.type = ScenarioType::SuddenBrake;
    c.duration_sec = 10.0;
    c.dt_sec = 0.05;

    SignalGenerator gen(c);
    auto samples = gen.generate();

    double min_ax = 0.0;
    for (const auto& s : samples) {
        if (s.ax < min_ax) min_ax = s.ax;
    }
    REQUIRE(min_ax < -0.3);
}

TEST_CASE("CurveLeftRight has periodic ay and gz", "[signal]") {
    ScenarioConfig c;
    c.type = ScenarioType::CurveLeftRight;
    c.duration_sec = 10.0;
    c.dt_sec = 0.05;
    c.frequency_hz = 0.5;

    SignalGenerator gen(c);
    auto samples = gen.generate();

    double max_ay = 0.0;
    double max_gz = 0.0;
    for (const auto& s : samples) {
        if (std::abs(s.ay) > max_ay) max_ay = std::abs(s.ay);
        if (std::abs(s.gz) > max_gz) max_gz = std::abs(s.gz);
    }
    REQUIRE(max_ay > 0.1);
    REQUIRE(max_gz > 10.0);
}

TEST_CASE("IrregularDrive with same seed is reproducible", "[signal]") {
    ScenarioConfig c;
    c.type = ScenarioType::IrregularDrive;
    c.duration_sec = 5.0;
    c.dt_sec = 0.05;
    c.seed = 42;

    SignalGenerator gen1(c);
    auto s1 = gen1.generate();

    SignalGenerator gen2(c);
    auto s2 = gen2.generate();

    REQUIRE(s1.size() == s2.size());
    for (size_t i = 0; i < s1.size(); ++i) {
        REQUIRE(s1[i].ax == s2[i].ax);
        REQUIRE(s1[i].ay == s2[i].ay);
        REQUIRE(s1[i].az == s2[i].az);
    }
}
