#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include "carsick/model.hpp"

using namespace carsick;
using Catch::Matchers::WithinAbs;

TEST_CASE("Stationary does not increase sickness", "[model]") {
    CarsickModel model;
    SensorSample s;
    s.ax = 0.0; s.ay = 0.0; s.az = 1.0;

    for (int i = 0; i < 200; ++i) {
        s.t_sec = i * 0.05;
        model.step(s);
    }
    REQUIRE(model.state().sickness < 1.0);
    REQUIRE(model.state().stage == SickStage::Normal);
}

TEST_CASE("Sudden brake increases sickness", "[model]") {
    CarsickModel model;

    // Stationary warmup
    SensorSample s;
    for (int i = 0; i < 100; ++i) {
        s.t_sec = i * 0.05;
        s.ax = 0.0; s.ay = 0.0; s.az = 1.0;
        model.step(s);
    }
    double before = model.state().sickness;

    // Brake pulse
    for (int i = 0; i < 20; ++i) {
        s.t_sec = (100 + i) * 0.05;
        s.ax = -0.8;
        model.step(s);
    }
    REQUIRE(model.state().sickness > before + 1.0);
}

TEST_CASE("Sickness recovers after motion stops", "[model]") {
    CarsickModel model;
    SensorSample s;

    // Build up sickness with repeated jolts
    for (int i = 0; i < 200; ++i) {
        s.t_sec = i * 0.05;
        s.ax = (i % 10 < 3) ? -0.5 : 0.0;
        s.ay = 0.0; s.az = 1.0;
        model.step(s);
    }
    double peak = model.state().sickness;

    // Recovery: stationary
    for (int i = 0; i < 1000; ++i) {
        s.t_sec = (200 + i) * 0.05;
        s.ax = 0.0; s.ay = 0.0; s.az = 1.0;
        model.step(s);
    }
    REQUIRE(model.state().sickness < peak);
}

TEST_CASE("FineVibration alone does not spike sickness rapidly", "[model]") {
    CarsickModel model;
    SensorSample s;

    for (int i = 0; i < 400; ++i) {
        s.t_sec = i * 0.05;
        double phase = (i % 2 == 0) ? 0.02 : -0.02;
        s.ax = 0.0; s.ay = 0.0; s.az = 1.0 + phase;
        model.step(s);
    }
    // Should stay below MildSickness after 20 sec of fine vibration
    REQUIRE(model.state().sickness < 60.0);
}

TEST_CASE("FineVibration + sudden event gives higher sickness via fragility", "[model]") {
    // Without vibration pre-conditioning
    CarsickModel model_clean;
    SensorSample s;
    for (int i = 0; i < 20; ++i) {
        s.t_sec = i * 0.05;
        s.ax = -0.5; s.ay = 0.0; s.az = 1.0;
        model_clean.step(s);
    }
    double sickness_clean = model_clean.state().sickness;

    // With vibration pre-conditioning
    CarsickModel model_vib;
    for (int i = 0; i < 400; ++i) {
        s.t_sec = i * 0.05;
        double phase = (i % 2 == 0) ? 0.03 : -0.03;
        s.ax = 0.0; s.ay = 0.0; s.az = 1.0 + phase;
        model_vib.step(s);
    }
    for (int i = 0; i < 20; ++i) {
        s.t_sec = (400 + i) * 0.05;
        s.ax = -0.5; s.ay = 0.0; s.az = 1.0;
        model_vib.step(s);
    }
    double sickness_vib = model_vib.state().sickness;

    REQUIRE(sickness_vib > sickness_clean);
}

TEST_CASE("Stage thresholds are correct", "[model]") {
    CarsickParams p;
    REQUIRE(classifyStage(0.0, p) == SickStage::Normal);
    REQUIRE(classifyStage(14.9, p) == SickStage::Normal);
    REQUIRE(classifyStage(15.0, p) == SickStage::Discomfort);
    REQUIRE(classifyStage(34.9, p) == SickStage::Discomfort);
    REQUIRE(classifyStage(35.0, p) == SickStage::MildSickness);
    REQUIRE(classifyStage(59.9, p) == SickStage::MildSickness);
    REQUIRE(classifyStage(60.0, p) == SickStage::Nausea);
    REQUIRE(classifyStage(84.9, p) == SickStage::Nausea);
    REQUIRE(classifyStage(85.0, p) == SickStage::Vomit);
    REQUIRE(classifyStage(100.0, p) == SickStage::Vomit);
}
