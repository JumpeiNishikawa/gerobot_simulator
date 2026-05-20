#pragma once

#include <cstdint>

namespace carsick {

enum class ScenarioType {
    Stationary,
    FineVibration,
    SuddenBrake,
    SuddenAcceleration,
    CurveLeftRight,
    SwayLowFrequency,
    IrregularDrive,
    RecoveryAfterMotion,
    VisualConflictFixedScreen,
    VisualOnlyMotion
};

struct ScenarioConfig {
    ScenarioType type = ScenarioType::Stationary;
    double duration_sec = 60.0;
    double dt_sec = 0.05;
    double noise_std = 0.005;
    double amplitude = 1.0;
    double frequency_hz = 0.2;
    unsigned int seed = 1;
};

} // namespace carsick
