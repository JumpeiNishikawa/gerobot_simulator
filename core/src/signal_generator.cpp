#include "carsick/signal_generator.hpp"
#include <cmath>
#include <random>

namespace carsick {

static constexpr double PI = 3.14159265358979323846;

SignalGenerator::SignalGenerator(const ScenarioConfig& config)
    : config_(config) {}

std::vector<SensorSample> SignalGenerator::generate() const {
    const auto& c = config_;
    int n = static_cast<int>(c.duration_sec / c.dt_sec);
    std::vector<SensorSample> samples;
    samples.reserve(n);

    std::mt19937 rng(c.seed);
    std::normal_distribution<double> noise(0.0, c.noise_std);

    for (int i = 0; i < n; ++i) {
        double t = i * c.dt_sec;
        SensorSample s;
        s.t_sec = t;

        switch (c.type) {
        case ScenarioType::Stationary:
            s.ax = noise(rng);
            s.ay = noise(rng);
            s.az = 1.0 + noise(rng);
            s.gx = noise(rng);
            s.gy = noise(rng);
            s.gz = noise(rng);
            break;

        case ScenarioType::FineVibration: {
            double freq = 12.0; // Hz
            double amp = 0.03 * c.amplitude;
            s.ax = noise(rng);
            s.ay = noise(rng);
            s.az = 1.0 + amp * std::sin(2.0 * PI * freq * t) + noise(rng);
            s.gx = noise(rng);
            s.gy = noise(rng);
            s.gz = noise(rng);
            break;
        }

        case ScenarioType::SuddenBrake: {
            s.ax = noise(rng);
            s.ay = noise(rng);
            s.az = 1.0 + noise(rng);
            // Brake pulse at 30-40% of duration
            double t_start = c.duration_sec * 0.3;
            double t_end = c.duration_sec * 0.3 + 1.0;
            if (t >= t_start && t < t_end) {
                double pulse = -0.8 * c.amplitude * std::sin(PI * (t - t_start) / (t_end - t_start));
                s.ax += pulse;
            }
            s.gx = noise(rng);
            s.gy = noise(rng);
            s.gz = noise(rng);
            break;
        }

        case ScenarioType::SuddenAcceleration: {
            s.ax = noise(rng);
            s.ay = noise(rng);
            s.az = 1.0 + noise(rng);
            double t_start = c.duration_sec * 0.3;
            double t_end = c.duration_sec * 0.3 + 1.0;
            if (t >= t_start && t < t_end) {
                double pulse = 0.6 * c.amplitude * std::sin(PI * (t - t_start) / (t_end - t_start));
                s.ax += pulse;
            }
            s.gx = noise(rng);
            s.gy = noise(rng);
            s.gz = noise(rng);
            break;
        }

        case ScenarioType::CurveLeftRight: {
            double freq = c.frequency_hz;
            double amp = 0.3 * c.amplitude;
            s.ax = noise(rng);
            s.ay = amp * std::sin(2.0 * PI * freq * t) + noise(rng);
            s.az = 1.0 + noise(rng);
            s.gx = noise(rng);
            s.gy = noise(rng);
            s.gz = 30.0 * c.amplitude * std::sin(2.0 * PI * freq * t) + noise(rng);
            break;
        }

        case ScenarioType::SwayLowFrequency: {
            double freq = c.frequency_hz;
            double amp = 0.2 * c.amplitude;
            s.ax = noise(rng);
            s.ay = amp * std::sin(2.0 * PI * freq * t) + noise(rng);
            s.az = 1.0 + noise(rng);
            s.gx = noise(rng);
            s.gy = noise(rng);
            s.gz = noise(rng);
            break;
        }

        case ScenarioType::IrregularDrive: {
            std::uniform_real_distribution<double> event_dist(0.0, 1.0);
            s.ax = noise(rng);
            s.ay = noise(rng);
            s.az = 1.0 + noise(rng);
            s.gx = noise(rng);
            s.gy = noise(rng);
            s.gz = noise(rng);
            double r = event_dist(rng);
            if (r < 0.05) {
                s.ax += (event_dist(rng) - 0.5) * 1.0 * c.amplitude;
            }
            if (r > 0.95) {
                s.ay += (event_dist(rng) - 0.5) * 0.6 * c.amplitude;
                s.gz += (event_dist(rng) - 0.5) * 40.0 * c.amplitude;
            }
            break;
        }

        case ScenarioType::RecoveryAfterMotion: {
            double half = c.duration_sec * 0.5;
            if (t < half) {
                double freq = c.frequency_hz;
                double amp = 0.3 * c.amplitude;
                s.ax = noise(rng);
                s.ay = amp * std::sin(2.0 * PI * freq * t) + noise(rng);
                s.az = 1.0 + noise(rng);
                s.gx = noise(rng);
                s.gy = noise(rng);
                s.gz = 20.0 * c.amplitude * std::sin(2.0 * PI * freq * t) + noise(rng);
            } else {
                s.ax = noise(rng);
                s.ay = noise(rng);
                s.az = 1.0 + noise(rng);
                s.gx = noise(rng);
                s.gy = noise(rng);
                s.gz = noise(rng);
            }
            break;
        }

        case ScenarioType::VisualConflictFixedScreen: {
            double freq = c.frequency_hz;
            double amp = 0.3 * c.amplitude;
            s.ax = noise(rng);
            s.ay = amp * std::sin(2.0 * PI * freq * t) + noise(rng);
            s.az = 1.0 + noise(rng);
            s.gx = noise(rng);
            s.gy = noise(rng);
            s.gz = 20.0 * c.amplitude * std::sin(2.0 * PI * freq * t) + noise(rng);
            s.visual_frame_diff = 0.05;
            s.visual_reliability = 0.3;
            break;
        }

        case ScenarioType::VisualOnlyMotion: {
            s.ax = noise(rng);
            s.ay = noise(rng);
            s.az = 1.0 + noise(rng);
            s.gx = noise(rng);
            s.gy = noise(rng);
            s.gz = noise(rng);
            s.visual_frame_diff = 0.8 * c.amplitude * (0.5 + 0.5 * std::sin(2.0 * PI * 0.5 * t));
            s.visual_reliability = 0.9;
            break;
        }
        }

        samples.push_back(s);
    }

    return samples;
}

} // namespace carsick
