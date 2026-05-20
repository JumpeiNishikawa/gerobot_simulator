from PySide6.QtWidgets import QWidget, QVBoxLayout
import pyqtgraph as pg


class PlotPanel(QWidget):
    def __init__(self):
        super().__init__()
        layout = QVBoxLayout(self)
        layout.setContentsMargins(0, 0, 0, 0)

        self._pw = pg.GraphicsLayoutWidget()
        layout.addWidget(self._pw)

        # Plot 1: accelerometer
        self._p1 = self._pw.addPlot(row=0, col=0, title="Acceleration (ax, ay, az)")
        self._p1.addLegend()
        self._p1.setLabel("bottom", "Time", units="s")

        # Plot 2: model internals
        self._p2 = self._pw.addPlot(row=1, col=0, title="event_load / background_stress")
        self._p2.addLegend()
        self._p2.setLabel("bottom", "Time", units="s")

        # Plot 3: sickness & stage
        self._p3 = self._pw.addPlot(row=2, col=0, title="Sickness & Stage")
        self._p3.addLegend()
        self._p3.setLabel("bottom", "Time", units="s")

        # Link x-axes
        self._p2.setXLink(self._p1)
        self._p3.setXLink(self._p1)

    def update_plots(self, df):
        self.clear_plots()
        t = df["t_sec"].values

        # Plot 1
        self._p1.plot(t, df["ax"].values, pen="r", name="ax")
        self._p1.plot(t, df["ay"].values, pen="g", name="ay")
        self._p1.plot(t, df["az"].values, pen="b", name="az")

        # Plot 2
        self._p2.plot(t, df["event_load"].values, pen="y", name="event_load")
        self._p2.plot(t, df["background_stress"].values, pen="c", name="background_stress")
        self._p2.plot(t, df["prediction_error"].values, pen="m", name="prediction_error")

        # Plot 3
        self._p3.plot(t, df["sickness"].values, pen=pg.mkPen("r", width=2), name="sickness")
        self._p3.plot(t, df["stage"].values * 20, pen=pg.mkPen("w", width=1, style=2), name="stage x20")

    def clear_plots(self):
        self._p1.clear()
        self._p2.clear()
        self._p3.clear()
