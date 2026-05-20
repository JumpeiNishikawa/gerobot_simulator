"""Example: run a simulation from Python and save CSV."""

import sys
import os

sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "python"))

from carsick_ui.bridge import (
    CarsickParams, ScenarioConfig, ScenarioType,
    simulate_scenario, outputs_to_dataframe,
)

config = ScenarioConfig()
config.type = int(ScenarioType.SuddenBrake)
config.duration_sec = 60.0
config.dt_sec = 0.05

params = CarsickParams()
outputs = simulate_scenario(config, params)
df = outputs_to_dataframe(outputs)

print(df[["t_sec", "sickness", "stage"]].tail(20))

out_path = os.path.join(os.path.dirname(__file__), "..", "data", "exported_logs", "example_output.csv")
df.to_csv(out_path, index=False)
print(f"\nSaved to {out_path}")
