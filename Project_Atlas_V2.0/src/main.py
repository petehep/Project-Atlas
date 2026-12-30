import sys
from PySide6.QtWidgets import QApplication, QStyleFactory
from core.database import AtlasDatabase
from core.engine import AtlasEngine
from gui.windows import OperatorWindow
from gui.network_display import NetworkDisplayBackend


def main():
    app = QApplication(sys.argv)
    # Force Fusion style for cross-platform consistency (as in V1.0).
    app.setStyle(QStyleFactory.create("Fusion"))

    db = AtlasDatabase()
    engine = AtlasEngine(db)

    # V2.0: a single display backend — the ESP32 LED driver over WiFi.
    # Host/port are read from settings so the SETTINGS tab takes effect on
    # restart (defaults: the ESP32 soft-AP 192.168.4.1:4001).
    display = NetworkDisplayBackend(
        host=db.get_setting("esp_host", "192.168.4.1"),
        port=int(db.get_setting("esp_port", "4001")),
    )
    engine.model_updated.connect(display.update_model)
    engine.brightness_changed.connect(display.set_brightness)

    operator_win = OperatorWindow(engine, display)
    operator_win.show()

    sys.exit(app.exec())


if __name__ == "__main__":
    main()
