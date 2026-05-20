from PySide6.QtWidgets import (
    QMainWindow, QWidget, QHBoxLayout, QVBoxLayout, QSplitter,
)
from PySide6.QtCore import Qt

from carsick_ui.bridge import (
    CarsickParams, ScenarioConfig, simulate_scenario, outputs_to_dataframe,
)
from carsick_ui.widgets.scenario_panel import ScenarioPanel
from carsick_ui.widgets.parameter_panel import ParameterPanel
from carsick_ui.widgets.plot_panel import PlotPanel
from carsick_ui.widgets.state_panel import StatePanel
from carsick_ui.widgets.log_panel import LogPanel


class MainWindow(QMainWindow):
    def __init__(self):
        super().__init__()
        self.setWindowTitle("Carsick Simulator")
        self.resize(1400, 800)

        self._params = CarsickParams()
        self._df = None

        # Panels
        self._scenario_panel = ScenarioPanel()
        self._param_panel = ParameterPanel()
        self._plot_panel = PlotPanel()
        self._state_panel = StatePanel()
        self._log_panel = LogPanel()

        # Connections
        self._scenario_panel.run_requested.connect(self._on_run)
        self._scenario_panel.reset_requested.connect(self._on_reset)
        self._param_panel.params_changed.connect(self._on_params_changed)
        self._log_panel.csv_export_requested.connect(self._on_csv_export)
        self._log_panel.csv_load_requested.connect(self._on_csv_load)

        # Layout
        left = QWidget()
        left_layout = QVBoxLayout(left)
        left_layout.addWidget(self._scenario_panel)
        left_layout.addWidget(self._param_panel)
        left_layout.addWidget(self._state_panel)
        left_layout.addWidget(self._log_panel)
        left_layout.addStretch()

        splitter = QSplitter(Qt.Orientation.Horizontal)
        splitter.addWidget(left)
        splitter.addWidget(self._plot_panel)
        splitter.setStretchFactor(0, 0)
        splitter.setStretchFactor(1, 1)

        self.setCentralWidget(splitter)

    def _on_run(self, config: ScenarioConfig):
        outputs = simulate_scenario(config, self._params)
        self._df = outputs_to_dataframe(outputs)
        self._plot_panel.update_plots(self._df)
        if len(self._df) > 0:
            last = self._df.iloc[-1]
            self._state_panel.update_state(last)

    def _on_reset(self):
        self._df = None
        self._plot_panel.clear_plots()
        self._state_panel.clear_state()

    def _on_params_changed(self, params: CarsickParams):
        self._params = params

    def _on_csv_export(self, path: str):
        if self._df is not None:
            self._df.to_csv(path, index=False)

    def _on_csv_load(self, path: str):
        import pandas as pd
        from carsick_ui.bridge import simulate_samples, SensorSample
        df = pd.read_csv(path)
        samples = []
        for _, row in df.iterrows():
            s = SensorSample()
            s.t_sec = float(row.get("time_ms", 0)) / 1000.0
            s.ax = float(row.get("ax", 0))
            s.ay = float(row.get("ay", 0))
            s.az = float(row.get("az", 1))
            s.gx = float(row.get("gx", 0))
            s.gy = float(row.get("gy", 0))
            s.gz = float(row.get("gz", 0))
            samples.append(s)
        outputs = simulate_samples(samples, self._params)
        self._df = outputs_to_dataframe(outputs)
        self._plot_panel.update_plots(self._df)
        if len(self._df) > 0:
            self._state_panel.update_state(self._df.iloc[-1])
