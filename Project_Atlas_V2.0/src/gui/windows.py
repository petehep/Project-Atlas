from PySide6.QtWidgets import (QMainWindow, QLabel, QVBoxLayout, QHBoxLayout, 
                    QWidget, QPushButton, QTimeEdit, QLineEdit, 
                    QFormLayout, QFrame, QTableWidget, QTableWidgetItem, 
                    QHeaderView, QMessageBox, QStackedWidget, QComboBox,
                    QApplication)
from PySide6.QtCore import Qt, QDateTime
from gui.themes import AtlasTheme
from core.models import HeatConfig

class OperatorWindow(QMainWindow):

    def _reboot_app(self):
        reply = QMessageBox.question(self, 'System Restart', 
                                   "Restart Atlas to apply new hardware settings?",
                                   QMessageBox.Yes | QMessageBox.No)
        if reply == QMessageBox.Yes:
            import os
            import sys
            # This effectively replaces the current process with a new one
            os.execv(sys.executable, ['python3'] + sys.argv)

    def _shutdown_app(self):
        reply = QMessageBox.question(self, 'System Shutdown', 
                    "Are you sure you want to exit Atlas?",
                    QMessageBox.Yes | QMessageBox.No)
        if reply == QMessageBox.Yes:
            from PySide6.QtWidgets import QApplication
            QApplication.quit()  # Kills ALL windows cleanly

            
    def closeEvent(self, event):
        # Professional Cleanup
        print("Atlas System: Initiating graceful shutdown...")
        # If we had hardware connected, we'd send 'Clear Screen' here: HARDWARE - Send CLEAR/OFFLINE frame to LED panels here before exit
        # Quit the WHOLE app (not just this window) — otherwise the separate
        # frameless LED output window stays open and covers the screen.
        QApplication.quit()
        event.accept()







    def __init__(self, engine, display=None):
        super().__init__()
        self.engine = engine
        self.display = display
        self.setWindowTitle("Atlas Operator Console")
        self.setStyleSheet(AtlasTheme.COCKPIT_BG)
        self.resize(900, 850)

        self._selected_heat_id = None
        central_widget = QWidget()
        self.setCentralWidget(central_widget)
        main_layout = QVBoxLayout(central_widget)

        # Custom Navigation Bar
        nav_bar = QHBoxLayout()
        self.btn_live = QPushButton("LIVE")
        self.btn_schedule = QPushButton("SCHEDULE")
        self.btn_settings = QPushButton("SETTINGS")
        self.nav_buttons = [self.btn_live, self.btn_schedule, self.btn_settings]
        
        for i, btn in enumerate(self.nav_buttons):
            btn.setFixedHeight(50)
            btn.setFixedWidth(290)
            btn.clicked.connect(lambda checked=False, index=i: self._switch_tab(index))
            nav_bar.addWidget(btn)
        main_layout.addLayout(nav_bar)

        self.stack = QStackedWidget()
        main_layout.addWidget(self.stack)

        self._setup_control_tab()
        self._setup_schedule_tab()
        self._setup_settings_tab()

        self._switch_tab(0)
        self.engine.model_updated.connect(self.refresh)

    def _switch_tab(self, index):
        self.stack.setCurrentIndex(index)
        active_css = "background-color: #0066CC; color: white; font-weight: bold; border: 2px solid #00FFFF; font-size: 16px;"
        inactive_css = "background-color: #333; color: white; border: 1px solid #555; font-size: 16px;"
        for i, btn in enumerate(self.nav_buttons):
            btn.setStyleSheet(active_css if i == index else inactive_css)

    def _setup_control_tab(self):
        page = QWidget()
        layout = QVBoxLayout(page)
        self.status_header = QLabel("LIVE FLIGHTLINE STATUS")
        self.status_header.setStyleSheet("color: #888; font-size: 14px; font-weight: bold;")
        layout.addWidget(self.status_header)
        self.heat_status = QLabel("WAITING")
        self.heat_status.setStyleSheet("color: #00FF00; font-family: 'Courier New'; font-size: 50px; font-weight: bold; background: black; border: 2px solid #333; padding: 20px;")
        self.heat_status.setAlignment(Qt.AlignCenter)
        layout.addWidget(self.heat_status)
        self.link_status = QLabel("ESP32 LINK: —")
        self.link_status.setAlignment(Qt.AlignCenter)
        self.link_status.setStyleSheet("color: #888; font-size: 14px; font-weight: bold; padding: 6px;")
        layout.addWidget(self.link_status)
        layout.addStretch()
        self.cancel_btn = QPushButton("ABORT / CANCEL ACTIVE HEAT")
        self.cancel_btn.setStyleSheet(AtlasTheme.BTN_CANCEL)
        self.cancel_btn.setFixedHeight(80)
        self.cancel_btn.clicked.connect(self.engine.cancel_active_heat)
        layout.addWidget(self.cancel_btn)
        self.stack.addWidget(page)

    def _setup_schedule_tab(self):
        page = QWidget()
        main_layout = QVBoxLayout(page)
        form_group = QFrame()
        form_group.setStyleSheet("background: #1A1A1A; border: 1px solid #333; border-radius: 5px;")
        form_layout = QFormLayout(form_group)
        self.edit_round = QLineEdit("1"); self.edit_heat_no = QLineEdit()
        self.edit_group = QLineEdit("A"); self.edit_dir = QLineEdit("LEFT")
        self.edit_open = QTimeEdit(); self.edit_open.setDisplayFormat("HH:mm")
        self.edit_close = QTimeEdit(); self.edit_close.setDisplayFormat("HH:mm")
        self.edit_end = QTimeEdit(); self.edit_end.setDisplayFormat("HH:mm")
        input_css = "color: white; background: #222; border: 1px solid #444; font-size: 18px; padding: 8px;"
        for w in [self.edit_round, self.edit_heat_no, self.edit_group, self.edit_dir,
                  self.edit_open, self.edit_close, self.edit_end]:
            w.setStyleSheet(input_css)
        form_layout.addRow("Round Number:", self.edit_round)
        form_layout.addRow("Heat Number:", self.edit_heat_no)
        form_layout.addRow("Group:", self.edit_group)
        form_layout.addRow("Thermalling Dir:", self.edit_dir)
        form_layout.addRow("Track Opens:", self.edit_open)
        form_layout.addRow("Track Closes:", self.edit_close)
        form_layout.addRow("Heat Ends:", self.edit_end)
        main_layout.addWidget(form_group)
        btn_layout = QHBoxLayout()
        self.save_btn = QPushButton("ADD NEW HEAT"); self.save_btn.setStyleSheet(AtlasTheme.BTN_MASTER_ARM); self.save_btn.setFixedHeight(60)
        self.save_btn.clicked.connect(self._save_to_db); btn_layout.addWidget(self.save_btn)
        self.push_btn = QPushButton("PUSH SCHEDULE"); self.push_btn.setStyleSheet("background: #064; color: white; border-radius: 5px; font-weight: bold;"); self.push_btn.setFixedHeight(60)
        self.push_btn.clicked.connect(self._push_schedule); btn_layout.addWidget(self.push_btn)
        self.clear_btn = QPushButton("NEW / CLEAR"); self.clear_btn.setStyleSheet("background: #444; color: white; border-radius: 5px; font-weight: bold;"); self.clear_btn.setFixedHeight(60)
        self.clear_btn.clicked.connect(self._prep_new_heat); btn_layout.addWidget(self.clear_btn)
        self.delete_btn = QPushButton("DELETE"); self.delete_btn.setStyleSheet("background: #700; color: white; border-radius: 5px; font-weight: bold;"); self.delete_btn.setFixedHeight(60); self.delete_btn.setVisible(False)
        self.delete_btn.clicked.connect(self._delete_selected); btn_layout.addWidget(self.delete_btn)
        main_layout.addLayout(btn_layout)
        self.schedule_table = QTableWidget(0, 8)
        self.schedule_table.setHorizontalHeaderLabels(["ID", "Round", "Heat", "Group", "Dir", "Open", "Close", "Status"])
        self.schedule_table.setColumnHidden(0, True)
        self.schedule_table.horizontalHeader().setSectionResizeMode(QHeaderView.Stretch)
        self.schedule_table.setSelectionBehavior(QTableWidget.SelectRows)
        self.schedule_table.setStyleSheet("background: #111; color: #EEE; gridline-color: #333; font-size: 14px;")
        self.schedule_table.cellClicked.connect(self._on_row_selected)
        main_layout.addWidget(self.schedule_table)
        self.stack.addWidget(page)
        self._update_schedule_table(); self._prep_new_heat()



    def _setup_settings_tab(self):
        from PySide6.QtWidgets import QSlider, QCheckBox
        from PySide6.QtCore import Qt

        page = QWidget()
        layout = QVBoxLayout(page)
        form_group = QFrame()
        form_group.setStyleSheet("background: #1A1A1A; border: 1px solid #333; border-radius: 5px;")
        form_layout = QFormLayout(form_group)
        input_css = "color: white; background: #222; border: 1px solid #444; font-size: 18px; padding: 8px;"

        self.edit_comp_name = QLineEdit()
        self.edit_comp_name.setStyleSheet(input_css)
        self.edit_comp_name.setText(self.engine.db.get_setting("competition_name", ""))

        # ESP32 network connection (V2.0 — the only display backend).
        self.edit_esp_host = QLineEdit()
        self.edit_esp_host.setStyleSheet(input_css)
        self.edit_esp_host.setText(self.engine.db.get_setting("esp_host", "192.168.4.1"))
        self.edit_esp_port = QLineEdit()
        self.edit_esp_port.setStyleSheet(input_css)
        self.edit_esp_port.setText(self.engine.db.get_setting("esp_port", "4001"))

        # BRIGHTNESS SLIDER
        brightness_val = int(self.engine.db.get_setting("brightness", 80))
        
        self.brightness_label = QLabel(self._brightness_label(brightness_val))
        self.brightness_label.setStyleSheet("color: #00FFFF; font-size: 18px; font-weight: bold;")

        self.brightness_slider = QSlider(Qt.Horizontal)
        self.brightness_slider.setMinimum(10)
        self.brightness_slider.setMaximum(100)
        self.brightness_slider.setSingleStep(10)
        self.brightness_slider.setTickInterval(10)
        self.brightness_slider.setTickPosition(QSlider.TicksBelow)
        self.brightness_slider.setValue(brightness_val)
        self.brightness_slider.setStyleSheet("""
            QSlider::groove:horizontal {
                background: #333; height: 8px; border-radius: 4px;
            }
            QSlider::handle:horizontal {
                background: #00FFFF; width: 22px; height: 22px;
                margin: -7px 0; border-radius: 11px;
            }
            QSlider::sub-page:horizontal {
                background: #0066CC; border-radius: 4px;
            }
        """)
        self.brightness_slider.valueChanged.connect(self._on_brightness_changed)

        # AUTO-BOOT TO CLOCK. Defaults to OFF; when ticked the app boots
        # straight into the display window without the operator console.


        #self.chk_auto_boot = QCheckBox("Boot straight to clock display (hide operator console)")
        #self.chk_auto_boot.setStyleSheet("color: #EEE; font-size: 15px;")


        self.chk_auto_boot = QCheckBox("✓ Boot straight to clock display (hide operator console)")
        self.chk_auto_boot.setStyleSheet("""
            QCheckBox {
                color: #FFCC00;
                font-size: 18px;
                font-weight: bold;
                padding: 8px;
                background: #2A2A2A;
                border: 2px solid #FFCC00;
                border-radius: 6px;
            }
            QCheckBox::indicator {
                width: 24px;
                height: 24px;
                border: 2px solid #FFCC00;
                border-radius: 4px;
                background: #1A1A1A;
            }
            QCheckBox::indicator:checked {
                background: #FFCC00;
                border: 2px solid #FF8800;
            }
        """)




        self.chk_auto_boot.setChecked(
            self.engine.db.get_bool_setting("auto_boot_enabled", False))

        form_layout.addRow("Competition Name:", self.edit_comp_name)
        form_layout.addRow("ESP32 Host:", self.edit_esp_host)
        form_layout.addRow("ESP32 Port:", self.edit_esp_port)

        # ESP32 onboard status (Phase B — protocol v2 get_status)
        self.esp_status_label = QLabel("ESP32 status: not queried")
        self.esp_status_label.setStyleSheet("color: #00FFFF; font-size: 15px;")
        self.esp_status_btn = QPushButton("REFRESH ESP32 STATUS")
        self.esp_status_btn.setFixedHeight(40)
        self.esp_status_btn.clicked.connect(self._refresh_esp_status)
        form_layout.addRow("ESP32:", self.esp_status_label)
        form_layout.addRow("", self.esp_status_btn)
        form_layout.addRow("Display Intensity:", self.brightness_label)
        form_layout.addRow("", self.brightness_slider)
        form_layout.addRow("Auto-Boot to Clock:", self.chk_auto_boot)
        layout.addWidget(form_group)



        save_btn = QPushButton("SAVE & APPLY")
        save_btn.setStyleSheet(AtlasTheme.BTN_MASTER_ARM)
        save_btn.setFixedHeight(60)
        save_btn.clicked.connect(self._save_settings)
        layout.addWidget(save_btn)

        # SYSTEM CONTROLS
        sys_group = QFrame()
        sys_group.setStyleSheet("background: #2A1A1A; border: 1px solid #700; border-radius: 5px; margin-top: 20px;")
        sys_layout = QHBoxLayout(sys_group)

        reboot_btn = QPushButton("RESTART ATLAS")
        reboot_btn.setStyleSheet("background: #444; color: white; font-weight: bold; border-radius: 5px;")
        reboot_btn.setFixedHeight(50)
        reboot_btn.clicked.connect(self._reboot_app)

        exit_btn = QPushButton("EXIT TO DESKTOP")
        exit_btn.setStyleSheet("background: #900; color: white; font-weight: bold; border-radius: 5px;")
        exit_btn.setFixedHeight(50)
        exit_btn.clicked.connect(self._shutdown_app)

        sys_layout.addWidget(reboot_btn)
        sys_layout.addWidget(exit_btn)
        layout.addWidget(sys_group)

        layout.addStretch()
        self.stack.addWidget(page)



    def _brightness_label(self, value):
        if value <= 20:   return f"Night ({value}%)"
        elif value <= 40: return f"Overcast ({value}%)"
        elif value <= 60: return f"Normal ({value}%)"
        elif value <= 80: return f"Bright Day ({value}%)"
        else:             return f"Full Sun ({value}%)"

    def _on_brightness_changed(self, value):
        self.brightness_label.setText(self._brightness_label(value))
        # Live update the simulator immediately - no restart needed
        self.engine.brightness_changed.emit(value)


    def _save_settings(self):
        self.engine.db.save_setting("competition_name", self.edit_comp_name.text())
        self.engine.db.save_setting("esp_host", self.edit_esp_host.text())
        self.engine.db.save_setting("esp_port", self.edit_esp_port.text())
        self.engine.db.save_setting("brightness", self.brightness_slider.value())

        # Auto-boot flag. Stored as "1"/"0"; defaults to OFF.
        self.engine.db.save_setting(
            "auto_boot_enabled", "1" if self.chk_auto_boot.isChecked() else "0")

        QMessageBox.information(self, "Settings Saved", "Settings saved.")

    def _on_row_selected(self, row, column):
        self._selected_heat_id = int(self.schedule_table.item(row, 0).text())
        # Load the form fields from the DATABASE row (not the table strings):
        # the table only shows HH:mm and has no heat-end column, and parsing
        # "HH:mm" back into a QTime proved fragile. The DB has the full epochs.
        heats = self.engine.db.get_todays_schedule()
        h = next((x for x in heats if x['id'] == self._selected_heat_id), None)
        if not h:
            return
        self.edit_round.setText(h.get('round_number') or '')
        self.edit_heat_no.setText(h.get('heat_number') or '')
        self.edit_group.setText(h.get('group_letter') or '')
        self.edit_dir.setText(h.get('thermalling_dir') or '')
        def to_qtime(secs): return QDateTime.fromSecsSinceEpoch(int(secs)).time()
        self.edit_open.setTime(to_qtime(h['track_open']))
        self.edit_close.setTime(to_qtime(h['track_close']))
        self.edit_end.setTime(to_qtime(h['heat_end']))
        self.save_btn.setText("UPDATE SELECTED HEAT"); self.delete_btn.setVisible(True)

    def _prep_new_heat(self):
        self._selected_heat_id = None; self.save_btn.setText("ADD NEW HEAT"); self.delete_btn.setVisible(False)
        heats = self.engine.db.get_todays_schedule(); next_no = len(heats) + 1
        self.edit_round.setText("1"); self.edit_group.setText("A")
        self.edit_heat_no.setText(str(next_no))
        now = QDateTime.currentDateTime().time()
        self.edit_open.setTime(now.addSecs(300)); self.edit_close.setTime(now.addSecs(600)); self.edit_end.setTime(now.addSecs(3600))

    def _save_to_db(self):
        today = QDateTime.currentDateTime().date()
        def to_unix(qtime): return QDateTime(today, qtime.time()).toSecsSinceEpoch()
        t_open = to_unix(self.edit_open); t_close = to_unix(self.edit_close)
        if t_close <= t_open:
            QMessageBox.critical(self, "Validation Error", "Track Close must be after Track Open!"); return
        was_update = self._selected_heat_id is not None
        config = HeatConfig(id=self._selected_heat_id, round_number=self.edit_round.text(), heat_number=self.edit_heat_no.text(), group_letter=self.edit_group.text(), thermalling_dir=self.edit_dir.text(), track_open=t_open, track_close=t_close, heat_end=to_unix(self.edit_end))
        self.engine.db.save_heat(config); self._update_schedule_table(); self._prep_new_heat()
        self._push_schedule()
        QMessageBox.information(self, "Saved",
            "Heat updated and pushed to the display." if was_update
            else "Heat added and pushed to the display.")

    def _delete_selected(self):
        if self._selected_heat_id:
            reply = QMessageBox.question(self, 'Confirm', 'Delete this heat?', QMessageBox.Yes | QMessageBox.No)
            if reply == QMessageBox.Yes:
                self.engine.db.delete_heat(self._selected_heat_id); self._update_schedule_table(); self._prep_new_heat()
                self._push_schedule()

    def _push_schedule(self):
        """Phase B: push the whole schedule to the ESP32 (protocol v2)."""
        if self.display is None:
            return
        heats = self.engine.db.get_todays_schedule()
        payload = {"type": "set_schedule", "heats": [
            {
                "id": h["id"],
                "round": h.get("round_number") or "",
                "heat": h.get("heat_number") or "",
                "group": h.get("group_letter") or "",
                "dir": (str(h.get("thermalling_dir") or ""))[:1].upper(),
                "track_open": int(h["track_open"]),
                "track_close": int(h["track_close"]),
                "heat_end": int(h["heat_end"]),
                "status": h.get("status") or "READY",
            } for h in heats
        ]}
        self.display.send_command(payload)

    def _refresh_esp_status(self):
        if self.display is None:
            self.esp_status_label.setText("ESP32 status: no backend")
            return
        st = self.display.get_status()
        if not st:
            self.esp_status_label.setText("ESP32 status: OFFLINE")
            return
        import datetime
        t = datetime.datetime.fromtimestamp(int(st.get("time", 0))).strftime("%H:%M:%S")
        fix = "GPS fix" if st.get("fix") else "no GPS"
        self.esp_status_label.setText(
            f"ESP32 time {t} ({fix}) · {len(st.get('schedule', []))} heats · "
            f"brightness {st.get('brightness', '?')}%")

    def _update_schedule_table(self):
        heats = self.engine.db.get_todays_schedule(); self.schedule_table.setRowCount(len(heats))
        for row, h in enumerate(heats):
            self.schedule_table.setItem(row, 0, QTableWidgetItem(str(h['id'])))
            self.schedule_table.setItem(row, 1, QTableWidgetItem(h.get('round_number') or ''))
            self.schedule_table.setItem(row, 2, QTableWidgetItem(h['heat_number'] or ''))
            self.schedule_table.setItem(row, 3, QTableWidgetItem(h.get('group_letter') or ''))
            self.schedule_table.setItem(row, 4, QTableWidgetItem(h['thermalling_dir'] or ''))
            t_open = QDateTime.fromSecsSinceEpoch(int(h['track_open'])).toString("HH:mm")
            t_close = QDateTime.fromSecsSinceEpoch(int(h['track_close'])).toString("HH:mm")
            self.schedule_table.setItem(row, 5, QTableWidgetItem(t_open)); self.schedule_table.setItem(row, 6, QTableWidgetItem(t_close))
            status_item = QTableWidgetItem(h['status'])
            if h['status'] == 'ACTIVE': status_item.setForeground(Qt.green)
            elif h['status'] == 'COMPLETED': status_item.setForeground(Qt.gray)
            elif h['status'] == 'CANCELLED': status_item.setForeground(Qt.red)
            self.schedule_table.setItem(row, 7, status_item)

    def refresh(self, model):
        if model.is_armed:
            msg = f"RD{model.round_number} HT{model.heat_number} GP{model.group_letter} {model.direction_arrow}\n{model.primary_timer}"
        else:
            msg = "WAITING"
        self.heat_status.setText(msg)

        # ESP32 link status (V2.0).
        if self.display is not None and self.display.is_connected():
            self.link_status.setText("ESP32 LINK: CONNECTED")
            self.link_status.setStyleSheet("color: #00FF00; font-size: 14px; font-weight: bold; padding: 6px;")
        else:
            self.link_status.setText("ESP32 LINK: OFFLINE")
            self.link_status.setStyleSheet("color: #FF4444; font-size: 14px; font-weight: bold; padding: 6px;")
