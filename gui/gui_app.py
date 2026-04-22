import csv
import os
import time
import tkinter as tk
from datetime import datetime

from serial_client import SerialClient


class IVFlowMonitorApp:
    """Desktop GUI for monitoring live IV flow data from the microcontroller."""

    GUI_UPDATE_INTERVAL_MS = 50
    DISPLAY_ALPHA = 0.15

    def __init__(self):
        # Serial client
        self.serial_client = SerialClient(baudrate=115200, timeout_s=0.1)

        # Runtime state
        self.latest_flow_ml_min = 0.0
        self.display_flow_ml_min = 0.0
        self.cumulative_ml = 0.0
        self.cumulative_paused = False
        self.last_flow_timestamp = None

        # Build GUI
        self.root = tk.Tk()
        self.root.title("IV Flow Monitor")
        self.root.geometry("560x580")

        self.valve_pos_var = tk.StringVar(value="--.---")
        self.flow_min_var = tk.StringVar(value="--.- mL/min")
        self.flow_hour_var = tk.StringVar(value="--.- mL/h")
        self.cumulative_var = tk.StringVar(value="0.0 mL")
        self.status_var = tk.StringVar(value="Starting...")
        self.filename_var = tk.StringVar(value="recording")

        self.latest_raw_sensor = 0.0
        self.latest_mode = "POT"
        self.recording = False
        self.record_file = None
        self.record_writer = None
        self.record_start_time = None
        self.record_filepath = None

        self._build_gui()
        self.root.protocol("WM_DELETE_WINDOW", self.on_close)

    def _build_gui(self):
        """Create all GUI widgets."""
        title_label = tk.Label(self.root, text="Live IV Monitor", font=("Arial", 22))
        title_label.pack(pady=10)

        valve_title_label = tk.Label(self.root, text="Valve Position (0-1)", font=("Arial", 12))
        valve_title_label.pack()

        valve_label = tk.Label(self.root, textvariable=self.valve_pos_var, font=("Arial", 20))
        valve_label.pack(pady=6)

        flow_min_title_label = tk.Label(self.root, text="Flow Rate", font=("Arial", 12))
        flow_min_title_label.pack()

        flow_min_label = tk.Label(self.root, textvariable=self.flow_min_var, font=("Arial", 28, "bold"))
        flow_min_label.pack(pady=6)

        flow_hour_title_label = tk.Label(self.root, text="Hourly Flow Rate", font=("Arial", 12))
        flow_hour_title_label.pack()

        flow_hour_label = tk.Label(self.root, textvariable=self.flow_hour_var, font=("Arial", 24, "bold"))
        flow_hour_label.pack(pady=6)

        cumulative_title_label = tk.Label(self.root, text="Cumulative Volume", font=("Arial", 12))
        cumulative_title_label.pack()

        cumulative_label = tk.Label(self.root, textvariable=self.cumulative_var, font=("Arial", 24, "bold"))
        cumulative_label.pack(pady=6)

        status_label = tk.Label(self.root, textvariable=self.status_var, font=("Arial", 11))
        status_label.pack(pady=10)

        mode_button_frame = tk.Frame(self.root)
        mode_button_frame.pack(pady=8)

        tof_button = tk.Button(
            mode_button_frame,
            text="Use Clip-on System",
            font=("Arial", 12),
            command=self.set_mode_tof,
        )
        tof_button.pack(side="left", padx=10)

        pot_button = tk.Button(
            mode_button_frame,
            text="Use Integrated System",
            font=("Arial", 12),
            command=self.set_mode_pot,
        )
        pot_button.pack(side="left", padx=10)

        cumulative_button_frame = tk.Frame(self.root)
        cumulative_button_frame.pack(pady=8)

        reset_button = tk.Button(
            cumulative_button_frame,
            text="Reset Cumulative",
            font=("Arial", 12),
            command=self.reset_cumulative,
        )
        reset_button.pack(side="left", padx=10)

        self.pause_button = tk.Button(
            cumulative_button_frame,
            text="Pause Cumulative",
            font=("Arial", 12),
            command=self.toggle_cumulative_pause,
        )
        self.pause_button.pack(side="left", padx=10)

        recording_frame = tk.Frame(self.root)
        recording_frame.pack(pady=8)

        tk.Label(recording_frame, text="Filename:", font=("Arial", 12)).pack(side="left", padx=(0, 4))

        tk.Entry(recording_frame, textvariable=self.filename_var, font=("Arial", 12), width=16).pack(side="left", padx=(0, 10))

        self.record_button = tk.Button(
            recording_frame,
            text="Start Recording",
            font=("Arial", 12),
            command=self.toggle_recording,
        )
        self.record_button.pack(side="left", padx=10)

    def _get_safe_filename(self, base: str) -> str:
        os.makedirs("data", exist_ok=True)
        path = os.path.join("data", f"{base}.csv")
        if not os.path.exists(path):
            return path
        i = 1
        while True:
            path = os.path.join("data", f"{base}_{i}.csv")
            if not os.path.exists(path):
                return path
            i += 1

    def toggle_recording(self):
        if self.recording:
            self.stop_recording()
        else:
            self.start_recording()

    def start_recording(self):
        base = self.filename_var.get().strip() or "recording"
        path = self._get_safe_filename(base)
        self.record_filepath = path
        self.record_file = open(path, "w", newline="", encoding="utf-8")
        self.record_file.write(f"# Created: {datetime.now().strftime('%Y-%m-%d %H:%M:%S')}\n")
        self.record_writer = csv.writer(self.record_file)
        self.record_writer.writerow(
            ["elapsed_s", "valve_pos", "ml_min_raw", "ml_min_display", "cumulative_ml", "raw_sensor", "mode"]
        )
        self.record_file.flush()
        self.record_start_time = time.time()
        self.recording = True
        self.record_button.config(text="Stop Recording")
        self.status_var.set(f"Recording to {os.path.basename(path)}")

    def stop_recording(self):
        self.recording = False
        if self.record_file:
            self.record_file.close()
            self.record_file = None
            self.record_writer = None
            self.record_button.config(text="Start Recording")
            self.status_var.set(f"Saved: {os.path.basename(self.record_filepath)}")
        self.record_start_time = None

    def connect_serial(self):
        """Connect to the firmware automatically by scanning available serial ports."""
        if self.serial_client.is_connected():
            return

        connected = self.serial_client.connect()
        if connected:
            self.last_flow_timestamp = time.time()
            self.status_var.set(f"Connected to {self.serial_client.port_name}")
            print(f"[INFO] Connected to {self.serial_client.port_name}")
        else:
            self.status_var.set("Could not find a serial device")
            print("[ERROR] Could not find a serial device")

    def disconnect_serial(self):
        """Disconnect the active serial connection."""
        self.serial_client.disconnect()

    def send_mode_command(self, command: str, status_message: str):
        """Send an input mode command to the firmware."""
        try:
            self.serial_client.send_line(command)
            self.status_var.set(status_message)
        except Exception as exc:
            self.status_var.set(f"Could not send command: {exc}")

    def set_mode_tof(self):
        """Switch the firmware input source to the clip-on system."""
        self.send_mode_command("MODE:TOF", "Switching to clip-on system...")

    def set_mode_pot(self):
        """Switch the firmware input source to the integrated system."""
        self.send_mode_command("MODE:POT", "Switching to integrated system...")

    def reset_cumulative(self):
        """Reset the cumulative volume counter."""
        self.cumulative_ml = 0.0
        self.cumulative_var.set(f"{self.cumulative_ml:.1f} mL")
        self.last_flow_timestamp = time.time()
        self.status_var.set("Cumulative volume reset")

    def toggle_cumulative_pause(self):
        """Pause or resume cumulative volume integration."""
        self.cumulative_paused = not self.cumulative_paused
        self.last_flow_timestamp = time.time()

        if self.cumulative_paused:
            self.pause_button.config(text="Resume Cumulative")
            self.status_var.set("Cumulative volume paused")
        else:
            self.pause_button.config(text="Pause Cumulative")
            self.status_var.set("Cumulative volume resumed")

    @staticmethod
    def is_ignored_line(line: str) -> bool:
        """Return True for informational lines that should not be parsed as data."""
        return (
            line.startswith("Starting")
            or line.startswith("Sensors ready")
            or line.startswith("mode=")
        )

    def handle_serial_line(self, line: str):
        """Parse one serial line and update GUI state if valid data is received."""
        if not line:
            return

        if line.startswith("ACK:"):
            self.status_var.set(line)
            return

        if line.startswith("NACK:MODE:TOF_UNAVAILABLE"):
            self.status_var.set("C unavailable, using integrated system")
            return

        if line.startswith("INFO:FALLBACK_TO_POT"):
            self.status_var.set("Clip-on system lost, switched to integrated system")
            return

        if self.is_ignored_line(line):
            return

        parts = line.split(",")
        if len(parts) != 4:
            return

        try:
            valve_pos = float(parts[0].strip())
            ml_min = float(parts[1].strip())
            raw_sensor = float(parts[2].strip())
            mode = parts[3].strip()
        except ValueError:
            return

        self.latest_raw_sensor = raw_sensor
        self.latest_mode = mode

        self.valve_pos_var.set(f"{valve_pos:.3f}")

        self.latest_flow_ml_min = ml_min
        self.display_flow_ml_min = (
            self.DISPLAY_ALPHA * ml_min
            + (1.0 - self.DISPLAY_ALPHA) * self.display_flow_ml_min
        )

        self.flow_min_var.set(f"{self.display_flow_ml_min:.1f} mL/min")
        self.flow_hour_var.set(f"{self.display_flow_ml_min * 60.0:.1f} mL/h")
        self.status_var.set("Live data OK")

        if self.recording and self.record_writer:
            elapsed = time.time() - self.record_start_time
            self.record_writer.writerow([
                f"{elapsed:.3f}",
                f"{valve_pos:.3f}",
                f"{ml_min:.2f}",
                f"{self.display_flow_ml_min:.2f}",
                f"{self.cumulative_ml:.2f}",
                f"{raw_sensor:.2f}",
                mode,
            ])
            self.record_file.flush()

    def update_gui(self):
        """Poll serial data, update displayed values, and integrate cumulative volume."""
        now = time.time()

        try:
            if not self.serial_client.is_connected():
                self.connect_serial()
            else:
                for line in self.serial_client.read_available_lines():
                    print("RX:", repr(line))
                    self.handle_serial_line(line)

            if self.last_flow_timestamp is None:
                self.last_flow_timestamp = now

            dt = now - self.last_flow_timestamp
            self.last_flow_timestamp = now

            if not self.cumulative_paused:
                self.cumulative_ml += self.latest_flow_ml_min * (dt / 60.0)
                self.cumulative_var.set(f"{self.cumulative_ml:.1f} mL")

        except Exception as exc:
            print("[SERIAL ERROR]", exc)
            self.status_var.set(f"Serial error: {exc}")
            self.disconnect_serial()

        self.root.after(self.GUI_UPDATE_INTERVAL_MS, self.update_gui)

    def on_close(self):
        """Clean up resources before closing the application."""
        if self.recording:
            self.stop_recording()
        self.disconnect_serial()
        self.root.destroy()

    def run(self):
        """Start the application."""
        self.connect_serial()
        self.update_gui()
        self.root.mainloop()