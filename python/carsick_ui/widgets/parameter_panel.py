from PySide6.QtWidgets import (
    QGroupBox, QFormLayout, QDoubleSpinBox, QPushButton,
    QVBoxLayout, QWidget,
)
from PySide6.QtCore import Signal

from carsick_ui.bridge import CarsickParams


# (attribute_name, label, min, max, default, decimals)
MAIN_PARAMS = [
    ("w_acc", "w_acc", 0, 20, 1.0, 2),
    ("w_jerk", "w_jerk", 0, 20, 3.0, 2),
    ("w_gyro", "w_gyro", 0, 20, 0.5, 2),
    ("input_gain", "input_gain", 0, 5, 0.5, 3),
    ("sickness_leak", "sickness_leak", 0.9, 1.0, 0.995, 4),
    ("vib_gain", "vib_gain", 0, 1, 0.05, 3),
    ("fragility_gain", "fragility_gain", 0, 5, 0.8, 2),
]

ADVANCED_PARAMS = [
    ("alpha_vibration", "alpha_vibration", 0, 1, 0.90, 3),
    ("beta_prediction", "beta_prediction", 0, 1, 0.95, 3),
    ("w_pred_acc", "w_pred_acc", 0, 10, 2.0, 2),
    ("vib_leak", "vib_leak", 0.99, 1.0, 0.9995, 5),
    ("vibration_noise_floor", "vib_noise_floor", 0, 0.5, 0.01, 4),
    ("conflict_gain", "conflict_gain", 0, 5, 0.1, 3),
    ("recovery_bias", "recovery_bias", 0, 5, 0.0, 3),
    ("th_normal", "th_normal", 0, 100, 15.0, 1),
    ("th_discomfort", "th_discomfort", 0, 100, 35.0, 1),
    ("th_mild", "th_mild", 0, 100, 60.0, 1),
    ("th_nausea", "th_nausea", 0, 100, 85.0, 1),
]


class ParameterPanel(QGroupBox):
    params_changed = Signal(object)

    def __init__(self):
        super().__init__("Parameters")
        layout = QVBoxLayout(self)

        self._spins = {}

        form = QFormLayout()
        for attr, label, lo, hi, default, dec in MAIN_PARAMS:
            spin = QDoubleSpinBox()
            spin.setRange(lo, hi)
            spin.setValue(default)
            spin.setDecimals(dec)
            spin.setSingleStep(10 ** (-dec))
            form.addRow(label + ":", spin)
            self._spins[attr] = spin
            spin.valueChanged.connect(self._emit_params)
        layout.addLayout(form)

        # Advanced (collapsible)
        self._adv_toggle = QPushButton("Advanced...")
        self._adv_toggle.setCheckable(True)
        layout.addWidget(self._adv_toggle)

        self._adv_widget = QWidget()
        adv_form = QFormLayout(self._adv_widget)
        for attr, label, lo, hi, default, dec in ADVANCED_PARAMS:
            spin = QDoubleSpinBox()
            spin.setRange(lo, hi)
            spin.setValue(default)
            spin.setDecimals(dec)
            spin.setSingleStep(10 ** (-dec))
            adv_form.addRow(label + ":", spin)
            self._spins[attr] = spin
            spin.valueChanged.connect(self._emit_params)
        layout.addWidget(self._adv_widget)
        self._adv_widget.hide()

        self._adv_toggle.toggled.connect(self._adv_widget.setVisible)

    def _emit_params(self):
        p = CarsickParams()
        for attr, spin in self._spins.items():
            setattr(p, attr, spin.value())
        self.params_changed.emit(p)
