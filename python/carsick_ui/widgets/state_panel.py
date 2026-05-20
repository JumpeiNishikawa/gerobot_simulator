from PySide6.QtWidgets import QGroupBox, QVBoxLayout, QLabel
from PySide6.QtCore import Qt

from carsick_ui.bridge import STAGE_NAMES, STAGE_COLORS


class StatePanel(QGroupBox):
    def __init__(self):
        super().__init__("Current State")
        layout = QVBoxLayout(self)

        self._stage_label = QLabel("Stage: --")
        self._stage_label.setAlignment(Qt.AlignmentFlag.AlignCenter)
        self._stage_label.setStyleSheet("font-size: 18px; font-weight: bold;")
        layout.addWidget(self._stage_label)

        self._led = QLabel()
        self._led.setFixedSize(40, 40)
        self._led.setAlignment(Qt.AlignmentFlag.AlignCenter)
        self._led.setStyleSheet(
            "background-color: #22c55e; border-radius: 20px;"
        )
        layout.addWidget(self._led, alignment=Qt.AlignmentFlag.AlignCenter)

        self._info = QLabel("sickness: --\nbackground_stress: --\nevent_load: --")
        layout.addWidget(self._info)

    def update_state(self, row):
        stage = int(row.get("stage", 0))
        sickness = row.get("sickness", 0)
        bg = row.get("background_stress", 0)
        el = row.get("event_load", 0)
        sc = row.get("sensory_conflict", 0)

        name = STAGE_NAMES.get(stage, "Unknown")
        color = STAGE_COLORS.get(stage, "#888")

        self._stage_label.setText(f"Stage: {name}")
        self._stage_label.setStyleSheet(
            f"font-size: 18px; font-weight: bold; color: {color};"
        )
        self._led.setStyleSheet(
            f"background-color: {color}; border-radius: 20px;"
        )
        self._info.setText(
            f"sickness: {sickness:.2f}\n"
            f"background_stress: {bg:.4f}\n"
            f"event_load: {el:.4f}\n"
            f"sensory_conflict: {sc:.4f}"
        )

    def clear_state(self):
        self._stage_label.setText("Stage: --")
        self._stage_label.setStyleSheet("font-size: 18px; font-weight: bold;")
        self._led.setStyleSheet(
            "background-color: #22c55e; border-radius: 20px;"
        )
        self._info.setText("sickness: --\nbackground_stress: --\nevent_load: --")
