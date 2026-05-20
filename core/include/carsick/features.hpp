#pragma once

#include "types.hpp"
#include "params.hpp"

namespace carsick {

Features computeFeatures(
    const SensorSample& sample,
    FeatureState& feature_state,
    const CarsickParams& params
);

} // namespace carsick
