#include "carsick/features.hpp"
#include <cmath>
#include <algorithm>

namespace carsick {

Features computeFeatures(
    const SensorSample& sample,
    FeatureState& fs,
    const CarsickParams& p
) {
    Features f;

    // 6.1 acc_mag, acc_excess
    f.acc_mag = std::sqrt(sample.ax * sample.ax + sample.ay * sample.ay + sample.az * sample.az);
    f.acc_excess = std::abs(f.acc_mag - 1.0);

    // 6.2 jerk (acc_delta)
    if (fs.initialized) {
        double dx = sample.ax - fs.prev_ax;
        double dy = sample.ay - fs.prev_ay;
        double dz = sample.az - fs.prev_az;
        f.acc_delta = std::sqrt(dx * dx + dy * dy + dz * dz);
    } else {
        f.acc_delta = 0.0;
    }

    // 6.3 gyro_mag
    f.gyro_mag = std::sqrt(sample.gx * sample.gx + sample.gy * sample.gy + sample.gz * sample.gz);
    f.gyro_mag_scaled = f.gyro_mag / p.gyro_scale;

    // 6.4 fine vibration
    fs.acc_lp = p.alpha_vibration * fs.acc_lp + (1.0 - p.alpha_vibration) * f.acc_mag;
    f.fine_vibration = std::abs(f.acc_mag - fs.acc_lp);
    f.vibration_input = std::max(0.0, f.fine_vibration - p.vibration_noise_floor);

    // 6.5 prediction error
    fs.pred_acc_mag = p.beta_prediction * fs.pred_acc_mag + (1.0 - p.beta_prediction) * f.acc_mag;
    f.prediction_error = std::abs(f.acc_mag - fs.pred_acc_mag);

    fs.pred_gyro_mag = p.beta_prediction * fs.pred_gyro_mag + (1.0 - p.beta_prediction) * f.gyro_mag;
    f.gyro_prediction_error = std::abs(f.gyro_mag - fs.pred_gyro_mag);
    f.gyro_prediction_error_scaled = f.gyro_prediction_error / p.gyro_scale;

    // 6.6 event_load
    f.event_load = p.w_acc * f.acc_excess
                 + p.w_jerk * f.acc_delta
                 + p.w_gyro * f.gyro_mag_scaled;

    // 6.7 sensory_conflict (initial: 0)
    f.sensory_conflict = 0.0;

    // predictability_support (initial: 0)
    f.predictability_support = 0.0;

    // update prev
    fs.prev_ax = sample.ax;
    fs.prev_ay = sample.ay;
    fs.prev_az = sample.az;
    fs.initialized = true;

    return f;
}

} // namespace carsick
