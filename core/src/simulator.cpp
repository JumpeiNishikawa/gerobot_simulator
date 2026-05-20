#include "carsick/simulator.hpp"
#include "carsick/signal_generator.hpp"
#include "carsick/model.hpp"

namespace carsick {

std::vector<SensorSample> generateSignal(const ScenarioConfig& config) {
    SignalGenerator gen(config);
    return gen.generate();
}

std::vector<StepOutput> simulateScenario(
    const ScenarioConfig& config,
    const CarsickParams& params
) {
    auto samples = generateSignal(config);
    return simulateSamples(samples, params);
}

std::vector<StepOutput> simulateSamples(
    const std::vector<SensorSample>& samples,
    const CarsickParams& params
) {
    CarsickModel model(params);
    std::vector<StepOutput> outputs;
    outputs.reserve(samples.size());

    for (const auto& s : samples) {
        outputs.push_back(model.step(s));
    }

    return outputs;
}

} // namespace carsick
