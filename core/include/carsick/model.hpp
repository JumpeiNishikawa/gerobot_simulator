#pragma once

#include "types.hpp"
#include "params.hpp"
#include "features.hpp"

namespace carsick {

SickStage classifyStage(double sickness, const CarsickParams& params);

void updateState(
    CarsickState& state,
    const Features& features,
    const CarsickParams& params
);

class CarsickModel {
public:
    CarsickModel();
    explicit CarsickModel(const CarsickParams& params);

    void reset();
    void reset(const CarsickParams& params);

    StepOutput step(const SensorSample& sample);

    const CarsickState& state() const;
    const CarsickParams& params() const;
    void setParams(const CarsickParams& params);

private:
    CarsickParams params_;
    CarsickState state_;
};

} // namespace carsick
