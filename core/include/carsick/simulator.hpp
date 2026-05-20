#pragma once

#include <vector>
#include "types.hpp"
#include "params.hpp"
#include "scenario.hpp"

namespace carsick {

std::vector<SensorSample> generateSignal(const ScenarioConfig& config);

std::vector<StepOutput> simulateScenario(
    const ScenarioConfig& config,
    const CarsickParams& params
);

std::vector<StepOutput> simulateSamples(
    const std::vector<SensorSample>& samples,
    const CarsickParams& params
);

} // namespace carsick
