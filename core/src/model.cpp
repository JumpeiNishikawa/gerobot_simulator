#include "carsick/model.hpp"
#include <algorithm>
#include <cmath>

namespace carsick {

SickStage classifyStage(double sickness, const CarsickParams& p) {
    if (sickness < p.th_normal)     return SickStage::Normal;
    if (sickness < p.th_discomfort) return SickStage::Discomfort;
    if (sickness < p.th_mild)       return SickStage::MildSickness;
    if (sickness < p.th_nausea)     return SickStage::Nausea;
    return SickStage::Vomit;
}

void updateState(
    CarsickState& s,
    const Features& f,
    const CarsickParams& p
) {
    // 7.1 vibration_stress
    s.vibration_stress = s.vibration_stress * p.vib_leak + p.vib_gain * f.vibration_input;
    s.vibration_stress = std::clamp(s.vibration_stress, 0.0, 100.0);

    // 7.2 background_stress (initial: = vibration_stress)
    s.background_stress = s.vibration_stress;

    // 7.3 fragility
    s.fragility = 1.0
                + p.fragility_gain * (s.background_stress / 100.0)
                + p.conflict_fragility_gain * f.sensory_conflict;

    // 7.4 instant_sickness_input
    double predictability_modifier = 1.0 + p.w_pred_acc * f.prediction_error;

    double support_modifier = std::max(0.0,
        1.0 - p.predictability_support_gain * f.predictability_support);

    double instant_sickness_input = f.event_load
                                  * s.fragility
                                  * predictability_modifier
                                  * support_modifier;

    // 7.5 sickness
    s.sickness = s.sickness * p.sickness_leak
               + p.input_gain * instant_sickness_input
               + p.conflict_gain * f.sensory_conflict
               - p.recovery_bias;
    s.sickness = std::clamp(s.sickness, 0.0, 100.0);

    // 7.6 stage
    s.stage = classifyStage(s.sickness, p);
}

// CarsickModel implementation

CarsickModel::CarsickModel() = default;

CarsickModel::CarsickModel(const CarsickParams& params)
    : params_(params) {}

void CarsickModel::reset() {
    state_ = CarsickState{};
}

void CarsickModel::reset(const CarsickParams& params) {
    params_ = params;
    state_ = CarsickState{};
}

StepOutput CarsickModel::step(const SensorSample& sample) {
    state_.t_sec = sample.t_sec;

    Features f = computeFeatures(sample, state_.feature_state, params_);
    updateState(state_, f, params_);

    StepOutput out;
    out.t_sec = sample.t_sec;
    out.ax = sample.ax;
    out.ay = sample.ay;
    out.az = sample.az;
    out.gx = sample.gx;
    out.gy = sample.gy;
    out.gz = sample.gz;

    out.acc_mag = f.acc_mag;
    out.acc_excess = f.acc_excess;
    out.acc_delta = f.acc_delta;
    out.gyro_mag = f.gyro_mag;
    out.fine_vibration = f.fine_vibration;
    out.vibration_stress = state_.vibration_stress;
    out.background_stress = state_.background_stress;

    out.event_load = f.event_load;
    out.prediction_error = f.prediction_error;
    out.sensory_conflict = f.sensory_conflict;
    out.predictability_support = f.predictability_support;
    out.fragility = state_.fragility;

    out.sickness = state_.sickness;
    out.stage = state_.stage;

    return out;
}

const CarsickState& CarsickModel::state() const { return state_; }
const CarsickParams& CarsickModel::params() const { return params_; }
void CarsickModel::setParams(const CarsickParams& params) { params_ = params; }

} // namespace carsick
