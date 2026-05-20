import sys
from PySide6.QtWidgets import QApplication
from carsick_ui.app import MainWindow


def main():
    app = QApplication(sys.argv)
    app.setApplicationName("Carsick Simulator")
    window = MainWindow()
    window.show()
    sys.exit(app.exec())


if __name__ == "__main__":
    main()
