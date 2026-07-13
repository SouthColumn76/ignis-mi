"""IGNIS Launcher — main window (PySide6)."""
import sys
from PySide6.QtWidgets import QApplication, QMainWindow, QLabel
from PySide6.QtCore import Qt


class MainWindow(QMainWindow):
    def __init__(self) -> None:
        super().__init__()
        self.setWindowTitle("IGNIS")
        self.resize(800, 500)
        label = QLabel("IGNIS — Integrated Game Native Injection System", self)
        label.setAlignment(Qt.AlignCenter)
        self.setCentralWidget(label)


def main() -> None:
    app = QApplication(sys.argv)
    window = MainWindow()
    window.show()
    sys.exit(app.exec())


if __name__ == "__main__":
    main()
