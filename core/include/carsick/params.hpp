#pragma once

namespace carsick {

struct CarsickParams {
    double dt_sec = 0.05;

    double alpha_vibration = 0.90;
    double beta_prediction = 0.95;

    double w_acc = 1.0;
    double w_jerk = 3.0;
    double w_gyro = 0.5;
    double gyro_scale = 100.0;

    double w_pred_acc = 2.0;
    double w_pred_gyro = 0.5;

    double vibration_noise_floor = 0.01;
    double vib_gain = 0.05;
    double vib_leak = 0.9995;

    double background_leak = 0.9995;
    double background_gain = 1.0;

    double fragility_gain = 0.8;
    double conflict_fragility_gain = 0.2;

    double input_gain = 0.5;
    double sickness_leak = 0.995;
    double conflict_gain = 0.1;
    double recovery_bias = 0.0;

    double predictability_support_gain = 0.2;

    double th_normal = 15.0;
    double th_discomfort = 35.0;
    double th_mild = 60.0;
    double th_nausea = 85.0;
};

} // namespace carsick
