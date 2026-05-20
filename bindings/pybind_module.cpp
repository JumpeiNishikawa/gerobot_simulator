#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
#include "carsick/types.hpp"
#include "carsick/params.hpp"
#include "carsick/scenario.hpp"
#include "carsick/model.hpp"
#include "carsick/simulator.hpp"
#include "carsick/csv.hpp"

namespace py = pybind11;
using namespace carsick;

PYBIND11_MODULE(carsick_core, m) {
    m.doc() = "Car sickness model core (C++)";

    // SickStage
    py::enum_<SickStage>(m, "SickStage")
        .value("Normal", SickStage::Normal)
        .value("Discomfort", SickStage::Discomfort)
        .value("MildSickness", SickStage::MildSickness)
        .value("Nausea", SickStage::Nausea)
        .value("Vomit", SickStage::Vomit);

    // ScenarioType
    py::enum_<ScenarioType>(m, "ScenarioType")
        .value("Stationary", ScenarioType::Stationary)
        .value("FineVibration", ScenarioType::FineVibration)
        .value("SuddenBrake", ScenarioType::SuddenBrake)
        .value("SuddenAcceleration", ScenarioType::SuddenAcceleration)
        .value("CurveLeftRight", ScenarioType::CurveLeftRight)
        .value("SwayLowFrequency", ScenarioType::SwayLowFrequency)
        .value("IrregularDrive", ScenarioType::IrregularDrive)
        .value("RecoveryAfterMotion", ScenarioType::RecoveryAfterMotion)
        .value("VisualConflictFixedScreen", ScenarioType::VisualConflictFixedScreen)
        .value("VisualOnlyMotion", ScenarioType::VisualOnlyMotion);

    // SensorSample
    py::class_<SensorSample>(m, "SensorSample")
        .def(py::init<>())
        .def_readwrite("t_sec", &SensorSample::t_sec)
        .def_readwrite("ax", &SensorSample::ax)
        .def_readwrite("ay", &SensorSample::ay)
        .def_readwrite("az", &SensorSample::az)
        .def_readwrite("gx", &SensorSample::gx)
        .def_readwrite("gy", &SensorSample::gy)
        .def_readwrite("gz", &SensorSample::gz)
        .def_readwrite("visual_frame_diff", &SensorSample::visual_frame_diff)
        .def_readwrite("visual_reliability", &SensorSample::visual_reliability)
        .def_readwrite("visual_fatigue", &SensorSample::visual_fatigue)
        .def_readwrite("audio_level", &SensorSample::audio_level)
        .def_readwrite("audio_peak", &SensorSample::audio_peak)
        .def_readwrite("audio_motion_sync", &SensorSample::audio_motion_sync);

    // CarsickParams
    py::class_<CarsickParams>(m, "CarsickParams")
        .def(py::init<>())
        .def_readwrite("dt_sec", &CarsickParams::dt_sec)
        .def_readwrite("alpha_vibration", &CarsickParams::alpha_vibration)
        .def_readwrite("beta_prediction", &CarsickParams::beta_prediction)
        .def_readwrite("w_acc", &CarsickParams::w_acc)
        .def_readwrite("w_jerk", &CarsickParams::w_jerk)
        .def_readwrite("w_gyro", &CarsickParams::w_gyro)
        .def_readwrite("gyro_scale", &CarsickParams::gyro_scale)
        .def_readwrite("w_pred_acc", &CarsickParams::w_pred_acc)
        .def_readwrite("w_pred_gyro", &CarsickParams::w_pred_gyro)
        .def_readwrite("vibration_noise_floor", &CarsickParams::vibration_noise_floor)
        .def_readwrite("vib_gain", &CarsickParams::vib_gain)
        .def_readwrite("vib_leak", &CarsickParams::vib_leak)
        .def_readwrite("background_leak", &CarsickParams::background_leak)
        .def_readwrite("background_gain", &CarsickParams::background_gain)
        .def_readwrite("fragility_gain", &CarsickParams::fragility_gain)
        .def_readwrite("conflict_fragility_gain", &CarsickParams::conflict_fragility_gain)
        .def_readwrite("input_gain", &CarsickParams::input_gain)
        .def_readwrite("sickness_leak", &CarsickParams::sickness_leak)
        .def_readwrite("conflict_gain", &CarsickParams::conflict_gain)
        .def_readwrite("recovery_bias", &CarsickParams::recovery_bias)
        .def_readwrite("predictability_support_gain", &CarsickParams::predictability_support_gain)
        .def_readwrite("th_normal", &CarsickParams::th_normal)
        .def_readwrite("th_discomfort", &CarsickParams::th_discomfort)
        .def_readwrite("th_mild", &CarsickParams::th_mild)
        .def_readwrite("th_nausea", &CarsickParams::th_nausea);

    // ScenarioConfig
    py::class_<ScenarioConfig>(m, "ScenarioConfig")
        .def(py::init<>())
        .def_readwrite("type", &ScenarioConfig::type)
        .def_readwrite("duration_sec", &ScenarioConfig::duration_sec)
        .def_readwrite("dt_sec", &ScenarioConfig::dt_sec)
        .def_readwrite("noise_std", &ScenarioConfig::noise_std)
        .def_readwrite("amplitude", &ScenarioConfig::amplitude)
        .def_readwrite("frequency_hz", &ScenarioConfig::frequency_hz)
        .def_readwrite("seed", &ScenarioConfig::seed);

    // StepOutput
    py::class_<StepOutput>(m, "StepOutput")
        .def(py::init<>())
        .def_readonly("t_sec", &StepOutput::t_sec)
        .def_readonly("ax", &StepOutput::ax)
        .def_readonly("ay", &StepOutput::ay)
        .def_readonly("az", &StepOutput::az)
        .def_readonly("gx", &StepOutput::gx)
        .def_readonly("gy", &StepOutput::gy)
        .def_readonly("gz", &StepOutput::gz)
        .def_readonly("acc_mag", &StepOutput::acc_mag)
        .def_readonly("acc_excess", &StepOutput::acc_excess)
        .def_readonly("acc_delta", &StepOutput::acc_delta)
        .def_readonly("gyro_mag", &StepOutput::gyro_mag)
        .def_readonly("fine_vibration", &StepOutput::fine_vibration)
        .def_readonly("vibration_stress", &StepOutput::vibration_stress)
        .def_readonly("background_stress", &StepOutput::background_stress)
        .def_readonly("event_load", &StepOutput::event_load)
        .def_readonly("prediction_error", &StepOutput::prediction_error)
        .def_readonly("sensory_conflict", &StepOutput::sensory_conflict)
        .def_readonly("predictability_support", &StepOutput::predictability_support)
        .def_readonly("fragility", &StepOutput::fragility)
        .def_readonly("sickness", &StepOutput::sickness)
        .def_readonly("stage", &StepOutput::stage)
        .def("to_dict", [](const StepOutput& o) {
            py::dict d;
            d["t_sec"] = o.t_sec;
            d["ax"] = o.ax; d["ay"] = o.ay; d["az"] = o.az;
            d["gx"] = o.gx; d["gy"] = o.gy; d["gz"] = o.gz;
            d["acc_mag"] = o.acc_mag;
            d["acc_excess"] = o.acc_excess;
            d["acc_delta"] = o.acc_delta;
            d["gyro_mag"] = o.gyro_mag;
            d["fine_vibration"] = o.fine_vibration;
            d["vibration_stress"] = o.vibration_stress;
            d["background_stress"] = o.background_stress;
            d["event_load"] = o.event_load;
            d["prediction_error"] = o.prediction_error;
            d["sensory_conflict"] = o.sensory_conflict;
            d["predictability_support"] = o.predictability_support;
            d["fragility"] = o.fragility;
            d["sickness"] = o.sickness;
            d["stage"] = static_cast<int>(o.stage);
            return d;
        });

    // CarsickModel
    py::class_<CarsickModel>(m, "CarsickModel")
        .def(py::init<>())
        .def(py::init<const CarsickParams&>())
        .def("reset", py::overload_cast<>(&CarsickModel::reset))
        .def("reset", py::overload_cast<const CarsickParams&>(&CarsickModel::reset))
        .def("step", &CarsickModel::step)
        .def("state", &CarsickModel::state, py::return_value_policy::reference_internal)
        .def("params", &CarsickModel::params, py::return_value_policy::reference_internal)
        .def("set_params", &CarsickModel::setParams);

    // CarsickState (read-only from Python)
    py::class_<CarsickState>(m, "CarsickState")
        .def_readonly("t_sec", &CarsickState::t_sec)
        .def_readonly("vibration_stress", &CarsickState::vibration_stress)
        .def_readonly("background_stress", &CarsickState::background_stress)
        .def_readonly("fragility", &CarsickState::fragility)
        .def_readonly("sickness", &CarsickState::sickness)
        .def_readonly("stage", &CarsickState::stage);

    // Free functions
    m.def("generate_signal", &generateSignal, "Generate sensor samples for a scenario");
    m.def("simulate_scenario", &simulateScenario, "Run a full scenario simulation");
    m.def("simulate_samples", &simulateSamples, "Run simulation on custom sensor samples");
    m.def("write_csv", &writeStepOutputsCsv, "Write StepOutputs to CSV");
    m.def("read_sensor_csv", &readSensorSamplesCsv, "Read SensorSamples from CSV");
}
