"""Bridge between C++ core and Python UI.

When carsick_core (C++ pybind11 module) is not available,
falls back to a pure-Python implementation for development.
"""

import pandas as pd

try:
    import carsick_core as cc
    HAS_NATIVE = True
except ImportError:
    HAS_NATIVE = False

# ---------------------------------------------------------------------------
# Pure-Python fallback (mirrors C++ core API)
# ---------------------------------------------------------------------------
if not HAS_NATIVE:
    import math
    import random
    from dataclasses import dataclass, field
    from enum import IntEnum

    class SickStage(IntEnum):
        Normal = 0
        Discomfort = 1
        MildSickness = 2
        Nausea = 3
        Vomit = 4

    class ScenarioType(IntEnum):
        Stationary = 0
        FineVibration = 1
        SuddenBrake = 2
        SuddenAcceleration = 3
        CurveLeftRight = 4
        SwayLowFrequency = 5
        IrregularDrive = 6
        RecoveryAfterMotion = 7
        VisualConflictFixedScreen = 8
        VisualOnlyMotion = 9

    @dataclass
    class SensorSample:
        t_sec: float = 0.0
        ax: float = 0.0; ay: float = 0.0; az: float = 1.0
        gx: float = 0.0; gy: float = 0.0; gz: float = 0.0
        visual_frame_diff: float = 0.0; visual_reliability: float = 1.0
        visual_fatigue: float = 0.0
        audio_level: float = 0.0; audio_peak: float = 0.0
        audio_motion_sync: float = 0.0

    @dataclass
    class CarsickParams:
        dt_sec: float = 0.05
        alpha_vibration: float = 0.90; beta_prediction: float = 0.95
        w_acc: float = 1.0; w_jerk: float = 3.0; w_gyro: float = 0.5
        gyro_scale: float = 100.0
        w_pred_acc: float = 2.0; w_pred_gyro: float = 0.5
        vibration_noise_floor: float = 0.01
        vib_gain: float = 0.05; vib_leak: float = 0.9995
        background_leak: float = 0.9995; background_gain: float = 1.0
        fragility_gain: float = 0.8; conflict_fragility_gain: float = 0.2
        input_gain: float = 0.5; sickness_leak: float = 0.995
        conflict_gain: float = 0.1; recovery_bias: float = 0.0
        predictability_support_gain: float = 0.2
        th_normal: float = 15.0; th_discomfort: float = 35.0
        th_mild: float = 60.0; th_nausea: float = 85.0

    @dataclass
    class ScenarioConfig:
        type: int = 0
        duration_sec: float = 60.0; dt_sec: float = 0.05
        noise_std: float = 0.005; amplitude: float = 1.0
        frequency_hz: float = 0.2; seed: int = 1

    @dataclass
    class _FeatureState:
        initialized: bool = False
        prev_ax: float = 0.0; prev_ay: float = 0.0; prev_az: float = 1.0
        acc_lp: float = 1.0; pred_acc_mag: float = 1.0; pred_gyro_mag: float = 0.0

    @dataclass
    class StepOutput:
        t_sec: float = 0.0
        ax: float = 0.0; ay: float = 0.0; az: float = 1.0
        gx: float = 0.0; gy: float = 0.0; gz: float = 0.0
        acc_mag: float = 0.0; acc_excess: float = 0.0; acc_delta: float = 0.0
        gyro_mag: float = 0.0; fine_vibration: float = 0.0
        vibration_stress: float = 0.0; background_stress: float = 0.0
        event_load: float = 0.0; prediction_error: float = 0.0
        sensory_conflict: float = 0.0; predictability_support: float = 0.0
        fragility: float = 1.0; sickness: float = 0.0; stage: int = 0

        def to_dict(self):
            return self.__dict__.copy()

    def _classify(sickness, p):
        if sickness < p.th_normal: return SickStage.Normal
        if sickness < p.th_discomfort: return SickStage.Discomfort
        if sickness < p.th_mild: return SickStage.MildSickness
        if sickness < p.th_nausea: return SickStage.Nausea
        return SickStage.Vomit

    class CarsickModel:
        def __init__(self, params=None):
            self._p = params or CarsickParams()
            self._vibration_stress = 0.0
            self._sickness = 0.0
            self._fs = _FeatureState()

        def reset(self, params=None):
            if params: self._p = params
            self._vibration_stress = 0.0
            self._sickness = 0.0
            self._fs = _FeatureState()

        def step(self, s):
            p = self._p; fs = self._fs
            acc_mag = math.sqrt(s.ax**2 + s.ay**2 + s.az**2)
            acc_excess = abs(acc_mag - 1.0)
            if fs.initialized:
                acc_delta = math.sqrt((s.ax-fs.prev_ax)**2+(s.ay-fs.prev_ay)**2+(s.az-fs.prev_az)**2)
            else:
                acc_delta = 0.0
            gyro_mag = math.sqrt(s.gx**2+s.gy**2+s.gz**2)
            gyro_mag_scaled = gyro_mag / p.gyro_scale
            fs.acc_lp = p.alpha_vibration*fs.acc_lp + (1-p.alpha_vibration)*acc_mag
            fine_vib = abs(acc_mag - fs.acc_lp)
            vib_input = max(0, fine_vib - p.vibration_noise_floor)
            fs.pred_acc_mag = p.beta_prediction*fs.pred_acc_mag + (1-p.beta_prediction)*acc_mag
            pred_err = abs(acc_mag - fs.pred_acc_mag)
            event_load = p.w_acc*acc_excess + p.w_jerk*acc_delta + p.w_gyro*gyro_mag_scaled

            self._vibration_stress = self._vibration_stress*p.vib_leak + p.vib_gain*vib_input
            self._vibration_stress = max(0, min(100, self._vibration_stress))
            bg = self._vibration_stress
            frag = 1.0 + p.fragility_gain*(bg/100.0)
            pred_mod = 1.0 + p.w_pred_acc*pred_err
            instant = event_load * frag * pred_mod
            self._sickness = self._sickness*p.sickness_leak + p.input_gain*instant - p.recovery_bias
            self._sickness = max(0, min(100, self._sickness))

            fs.prev_ax=s.ax; fs.prev_ay=s.ay; fs.prev_az=s.az; fs.initialized=True

            o = StepOutput()
            o.t_sec=s.t_sec; o.ax=s.ax; o.ay=s.ay; o.az=s.az
            o.gx=s.gx; o.gy=s.gy; o.gz=s.gz
            o.acc_mag=acc_mag; o.acc_excess=acc_excess; o.acc_delta=acc_delta
            o.gyro_mag=gyro_mag; o.fine_vibration=fine_vib
            o.vibration_stress=self._vibration_stress; o.background_stress=bg
            o.event_load=event_load; o.prediction_error=pred_err
            o.fragility=frag; o.sickness=self._sickness
            o.stage=int(_classify(self._sickness, p))
            return o

    def generate_signal(config):
        c = config; rng = random.Random(c.seed)
        n = int(c.duration_sec / c.dt_sec)
        samples = []
        for i in range(n):
            t = i * c.dt_sec
            s = SensorSample(t_sec=t)
            ns = lambda: rng.gauss(0, c.noise_std)
            typ = ScenarioType(c.type)
            if typ == ScenarioType.Stationary:
                s.ax=ns(); s.ay=ns(); s.az=1.0+ns()
            elif typ == ScenarioType.FineVibration:
                s.az = 1.0 + 0.03*c.amplitude*math.sin(2*math.pi*12*t) + ns()
                s.ax=ns(); s.ay=ns()
            elif typ == ScenarioType.SuddenBrake:
                s.ax=ns(); s.ay=ns(); s.az=1.0+ns()
                ts=c.duration_sec*0.3; te=ts+1.0
                if ts<=t<te:
                    s.ax += -0.8*c.amplitude*math.sin(math.pi*(t-ts)/(te-ts))
            elif typ == ScenarioType.CurveLeftRight:
                s.ay = 0.3*c.amplitude*math.sin(2*math.pi*c.frequency_hz*t)+ns()
                s.gz = 30*c.amplitude*math.sin(2*math.pi*c.frequency_hz*t)+ns()
                s.ax=ns(); s.az=1.0+ns()
            elif typ == ScenarioType.SwayLowFrequency:
                s.ay = 0.2*c.amplitude*math.sin(2*math.pi*c.frequency_hz*t)+ns()
                s.ax=ns(); s.az=1.0+ns()
            elif typ == ScenarioType.RecoveryAfterMotion:
                half = c.duration_sec*0.5
                if t < half:
                    s.ay = 0.3*c.amplitude*math.sin(2*math.pi*c.frequency_hz*t)+ns()
                    s.gz = 20*c.amplitude*math.sin(2*math.pi*c.frequency_hz*t)+ns()
                    s.ax=ns(); s.az=1.0+ns()
                else:
                    s.ax=ns(); s.ay=ns(); s.az=1.0+ns()
            else:
                s.ax=ns(); s.ay=ns(); s.az=1.0+ns()
            s.gx=ns(); s.gy=ns()
            if not hasattr(s, '_gz_set'):
                s.gz = s.gz if s.gz != 0.0 else ns()
            samples.append(s)
        return samples

    def simulate_scenario(config, params):
        samples = generate_signal(config)
        return simulate_samples(samples, params)

    def simulate_samples(samples, params):
        model = CarsickModel(params)
        return [model.step(s) for s in samples]

    # Make cc-like module available
    class _cc:
        SickStage = SickStage
        ScenarioType = ScenarioType
        SensorSample = SensorSample
        CarsickParams = CarsickParams
        ScenarioConfig = ScenarioConfig
        StepOutput = StepOutput
        CarsickModel = CarsickModel
        generate_signal = staticmethod(generate_signal)
        simulate_scenario = staticmethod(simulate_scenario)
        simulate_samples = staticmethod(simulate_samples)
    cc = _cc

# ---------------------------------------------------------------------------
# Public API
# ---------------------------------------------------------------------------

if HAS_NATIVE:
    SickStage = cc.SickStage
    ScenarioType = cc.ScenarioType
    SensorSample = cc.SensorSample
    CarsickParams = cc.CarsickParams
    ScenarioConfig = cc.ScenarioConfig
    StepOutput = cc.StepOutput
    CarsickModel = cc.CarsickModel
    generate_signal = cc.generate_signal
    simulate_scenario = cc.simulate_scenario
    simulate_samples = cc.simulate_samples


def outputs_to_dataframe(outputs):
    return pd.DataFrame([o.to_dict() for o in outputs])


STAGE_NAMES = {
    0: "Normal",
    1: "Discomfort",
    2: "MildSickness",
    3: "Nausea",
    4: "Vomit",
}

STAGE_COLORS = {
    0: "#22c55e",   # green
    1: "#a3e635",   # yellow-green
    2: "#facc15",   # yellow
    3: "#a855f7",   # purple
    4: "#ef4444",   # red
}
