from PySide6.QtWidgets import (
    QGroupBox, QVBoxLayout, QHBoxLayout, QComboBox,
    QDoubleSpinBox, QSpinBox, QPushButton, QLabel, QFormLayout,
)
from PySide6.QtCore import Signal

from carsick_ui.bridge import ScenarioConfig, ScenarioType


SCENARIO_NAMES = [
    ("Stationary", 0),
    ("FineVibration", 1),
    ("SuddenBrake", 2),
    ("SuddenAcceleration", 3),
    ("CurveLeftRight", 4),
    ("SwayLowFrequency", 5),
    ("IrregularDrive", 6),
    ("RecoveryAfterMotion", 7),
    ("VisualConflictFixedScreen", 8),
    ("VisualOnlyMotion", 9),
]


class ScenarioPanel(QGroupBox):
    run_requested = Signal(object)
    reset_requested = Signal()

    def __init__(self):
        super().__init__("Scenario")
        layout = QFormLayout(self)

        self._type_combo = QComboBox()
        for name, _ in SCENARIO_NAMES:
            self._type_combo.addItem(name)
        layout.addRow("Type:", self._type_combo)

        self._duration = QDoubleSpinBox()
        self._duration.setRange(1.0, 600.0)
        self._duration.setValue(60.0)
        self._duration.setSuffix(" sec")
        layout.addRow("Duration:", self._duration)

        self._dt = QDoubleSpinBox()
        self._dt.setRange(0.01, 1.0)
        self._dt.setValue(0.05)
        self._dt.setDecimals(3)
        self._dt.setSuffix(" sec")
        layout.addRow("dt:", self._dt)

        self._amplitude = QDoubleSpinBox()
        self._amplitude.setRange(0.01, 10.0)
        self._amplitude.setValue(1.0)
        self._amplitude.setDecimals(2)
        layout.addRow("Amplitude:", self._amplitude)

        self._freq = QDoubleSpinBox()
        self._freq.setRange(0.01, 50.0)
        self._freq.setValue(0.2)
        self._freq.setDecimals(2)
        self._freq.setSuffix(" Hz")
        layout.addRow("Frequency:", self._freq)

        self._noise = QDoubleSpinBox()
        self._noise.setRange(0.0, 1.0)
        self._noise.setValue(0.005)
        self._noise.setDecimals(4)
        layout.addRow("Noise std:", self._noise)

        self._seed = QSpinBox()
        self._seed.setRange(0, 999999)
        self._seed.setValue(1)
        layout.addRow("Seed:", self._seed)

        btn_layout = QHBoxLayout()
        self._run_btn = QPushButton("Run")
        self._reset_btn = QPushButton("Reset")
        btn_layout.addWidget(self._run_btn)
        btn_layout.addWidget(self._reset_btn)
        layout.addRow(btn_layout)

        self._run_btn.clicked.connect(self._on_run)
        self._reset_btn.clicked.connect(self.reset_requested.emit)

    def _on_run(self):
        config = ScenarioConfig()
        idx = self._type_combo.currentIndex()
        config.type = SCENARIO_NAMES[idx][1]
        config.duration_sec = self._duration.value()
        config.dt_sec = self._dt.value()
        config.amplitude = self._amplitude.value()
        config.frequency_hz = self._freq.value()
        config.noise_std = self._noise.value()
        config.seed = self._seed.value()
        self.run_requested.emit(config)
