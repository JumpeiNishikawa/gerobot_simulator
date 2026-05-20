#pragma once

#include <string>
#include <vector>
#include "types.hpp"

namespace carsick {

void writeStepOutputsCsv(const std::string& path, const std::vector<StepOutput>& outputs);
std::vector<SensorSample> readSensorSamplesCsv(const std::string& path);

} // namespace carsick
