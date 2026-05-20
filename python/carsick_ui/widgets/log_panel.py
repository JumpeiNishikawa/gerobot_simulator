from PySide6.QtWidgets import (
    QGroupBox, QVBoxLayout, QPushButton, QFileDialog,
)
from PySide6.QtCore import Signal


class LogPanel(QGroupBox):
    csv_export_requested = Signal(str)
    csv_load_requested = Signal(str)

    def __init__(self):
        super().__init__("Log / CSV")
        layout = QVBoxLayout(self)

        self._export_btn = QPushButton("Export CSV...")
        self._load_btn = QPushButton("Load Sensor CSV...")
        layout.addWidget(self._export_btn)
        layout.addWidget(self._load_btn)

        self._export_btn.clicked.connect(self._on_export)
        self._load_btn.clicked.connect(self._on_load)

    def _on_export(self):
        path, _ = QFileDialog.getSaveFileName(
            self, "Export CSV", "", "CSV files (*.csv)"
        )
        if path:
            self.csv_export_requested.emit(path)

    def _on_load(self):
        path, _ = QFileDialog.getOpenFileName(
            self, "Load Sensor CSV", "", "CSV files (*.csv)"
        )
        if path:
            self.csv_load_requested.emit(path)
