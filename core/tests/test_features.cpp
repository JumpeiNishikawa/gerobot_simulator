#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include "carsick/features.hpp"

using namespace carsick;
using Catch::Matchers::WithinAbs;

TEST_CASE("Stationary input gives acc_mag ~1.0", "[features]") {
    SensorSample s;
    s.ax = 0.0; s.ay = 0.0; s.az = 1.0;
    FeatureState fs;
    CarsickParams p;

    auto f = computeFeatures(s, fs, p);
    REQUIRE_THAT(f.acc_mag, WithinAbs(1.0, 1e-9));
    REQUIRE_THAT(f.acc_excess, WithinAbs(0.0, 1e-9));
}

TEST_CASE("Stationary input gives acc_delta ~0", "[features]") {
    SensorSample s;
    s.ax = 0.0; s.ay = 0.0; s.az = 1.0;
    FeatureState fs;
    CarsickParams p;

    // First sample: not initialized yet
    computeFeatures(s, fs, p);
    // Second sample: same values
    auto f = computeFeatures(s, fs, p);
    REQUIRE_THAT(f.acc_delta, WithinAbs(0.0, 1e-9));
}

TEST_CASE("Sudden change increases acc_delta", "[features]") {
    CarsickParams p;
    FeatureState fs;

    SensorSample s1;
    s1.ax = 0.0; s1.ay = 0.0; s1.az = 1.0;
    computeFeatures(s1, fs, p);

    SensorSample s2;
    s2.ax = -0.5; s2.ay = 0.0; s2.az = 1.0;
    auto f = computeFeatures(s2, fs, p);
    REQUIRE(f.acc_delta > 0.4);
}

TEST_CASE("High-freq small vibration increases fine_vibration", "[features]") {
    CarsickParams p;
    FeatureState fs;

    // Feed several cycles of small vibration
    double max_vib = 0.0;
    for (int i = 0; i < 100; ++i) {
        SensorSample s;
        double phase = (i % 2 == 0) ? 0.02 : -0.02;
        s.az = 1.0 + phase;
        auto f = computeFeatures(s, fs, p);
        if (f.fine_vibration > max_vib) max_vib = f.fine_vibration;
    }
    REQUIRE(max_vib > 0.01);
}
