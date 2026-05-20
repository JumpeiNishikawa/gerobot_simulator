#pragma once

#include <vector>
#include "types.hpp"
#include "scenario.hpp"

namespace carsick {

class SignalGenerator {
public:
    explicit SignalGenerator(const ScenarioConfig& config);
    std::vector<SensorSample> generate() const;

private:
    ScenarioConfig config_;
};

} // namespace carsick
