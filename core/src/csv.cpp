#include "carsick/csv.hpp"
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace carsick {

static const char* stageName(SickStage s) {
    switch (s) {
        case SickStage::Normal:      return "Normal";
        case SickStage::Discomfort:  return "Discomfort";
        case SickStage::MildSickness:return "MildSickness";
        case SickStage::Nausea:      return "Nausea";
        case SickStage::Vomit:       return "Vomit";
    }
    return "Unknown";
}

void writeStepOutputsCsv(const std::string& path, const std::vector<StepOutput>& outputs) {
    std::ofstream ofs(path);
    if (!ofs.is_open()) {
        throw std::runtime_error("Cannot open file: " + path);
    }

    ofs << "time_ms,ax,ay,az,gx,gy,gz,"
        << "acc_mag,acc_excess,acc_delta,gyro_mag,"
        << "fine_vibration,vibration_stress,background_stress,"
        << "event_load,prediction_error,sensory_conflict,predictability_support,"
        << "fragility,sickness,stage_id,stage_name\n";

    for (const auto& o : outputs) {
        ofs << static_cast<int64_t>(o.t_sec * 1000.0) << ","
            << o.ax << "," << o.ay << "," << o.az << ","
            << o.gx << "," << o.gy << "," << o.gz << ","
            << o.acc_mag << "," << o.acc_excess << "," << o.acc_delta << "," << o.gyro_mag << ","
            << o.fine_vibration << "," << o.vibration_stress << "," << o.background_stress << ","
            << o.event_load << "," << o.prediction_error << ","
            << o.sensory_conflict << "," << o.predictability_support << ","
            << o.fragility << "," << o.sickness << ","
            << static_cast<int>(o.stage) << "," << stageName(o.stage) << "\n";
    }
}

std::vector<SensorSample> readSensorSamplesCsv(const std::string& path) {
    std::ifstream ifs(path);
    if (!ifs.is_open()) {
        throw std::runtime_error("Cannot open file: " + path);
    }

    std::vector<SensorSample> samples;
    std::string line;

    // Read header
    if (!std::getline(ifs, line)) return samples;

    // Parse header to find column indices
    std::istringstream hss(line);
    std::vector<std::string> headers;
    std::string col;
    while (std::getline(hss, col, ',')) {
        // trim whitespace
        while (!col.empty() && col.front() == ' ') col.erase(col.begin());
        while (!col.empty() && col.back() == ' ') col.pop_back();
        headers.push_back(col);
    }

    auto findCol = [&](const std::string& name) -> int {
        for (size_t i = 0; i < headers.size(); ++i) {
            if (headers[i] == name) return static_cast<int>(i);
        }
        return -1;
    };

    int ci_time = findCol("time_ms");
    int ci_ax = findCol("ax");
    int ci_ay = findCol("ay");
    int ci_az = findCol("az");
    int ci_gx = findCol("gx");
    int ci_gy = findCol("gy");
    int ci_gz = findCol("gz");

    if (ci_ax < 0 || ci_ay < 0 || ci_az < 0 || ci_gx < 0 || ci_gy < 0 || ci_gz < 0) {
        throw std::runtime_error("CSV missing required columns: ax,ay,az,gx,gy,gz");
    }

    while (std::getline(ifs, line)) {
        if (line.empty()) continue;
        std::istringstream lss(line);
        std::vector<double> vals;
        std::string token;
        while (std::getline(lss, token, ',')) {
            try {
                vals.push_back(std::stod(token));
            } catch (...) {
                vals.push_back(0.0);
            }
        }

        auto getVal = [&](int idx) -> double {
            if (idx < 0 || idx >= static_cast<int>(vals.size())) return 0.0;
            return vals[idx];
        };

        SensorSample s;
        s.t_sec = (ci_time >= 0) ? getVal(ci_time) / 1000.0 : 0.0;
        s.ax = getVal(ci_ax);
        s.ay = getVal(ci_ay);
        s.az = getVal(ci_az);
        s.gx = getVal(ci_gx);
        s.gy = getVal(ci_gy);
        s.gz = getVal(ci_gz);

        samples.push_back(s);
    }

    return samples;
}

} // namespace carsick
