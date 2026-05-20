#pragma once

#include <cmath>
#include <cstdint>

namespace carsick {

enum class SickStage {
    Normal = 0,
    Discomfort = 1,
    MildSickness = 2,
    Nausea = 3,
    Vomit = 4
};

struct SensorSample {
    double t_sec = 0.0;

    double ax = 0.0;
    double ay = 0.0;
    double az = 1.0;

    double gx = 0.0;
    double gy = 0.0;
    double gz = 0.0;

    double visual_frame_diff = 0.0;
    double visual_reliability = 1.0;
    double visual_fatigue = 0.0;

    double audio_level = 0.0;
    double audio_peak = 0.0;
    double audio_motion_sync = 0.0;
};

struct FeatureState {
    bool initialized = false;

    double prev_ax = 0.0;
    double prev_ay = 0.0;
    double prev_az = 1.0;

    double acc_lp = 1.0;
    double pred_acc_mag = 1.0;
    double pred_gyro_mag = 0.0;
};

struct Features {
    double acc_mag = 0.0;
    double acc_excess = 0.0;
    double acc_delta = 0.0;
    double gyro_mag = 0.0;
    double gyro_mag_scaled = 0.0;

    double fine_vibration = 0.0;
    double vibration_input = 0.0;

    double prediction_error = 0.0;
    double gyro_prediction_error = 0.0;
    double gyro_prediction_error_scaled = 0.0;

    double event_load = 0.0;
    double sensory_conflict = 0.0;
    double predictability_support = 0.0;
};

struct CarsickState {
    double t_sec = 0.0;

    double vibration_stress = 0.0;
    double background_stress = 0.0;
    double fragility = 1.0;
    double sickness = 0.0;

    SickStage stage = SickStage::Normal;

    FeatureState feature_state;
};

struct StepOutput {
    double t_sec = 0.0;

    double ax = 0.0;
    double ay = 0.0;
    double az = 1.0;
    double gx = 0.0;
    double gy = 0.0;
    double gz = 0.0;

    double acc_mag = 0.0;
    double acc_excess = 0.0;
    double acc_delta = 0.0;
    double gyro_mag = 0.0;
    double fine_vibration = 0.0;
    double vibration_stress = 0.0;
    double background_stress = 0.0;

    double event_load = 0.0;
    double prediction_error = 0.0;
    double sensory_conflict = 0.0;
    double predictability_support = 0.0;
    double fragility = 1.0;

    double sickness = 0.0;
    SickStage stage = SickStage::Normal;
};

} // namespace carsick
