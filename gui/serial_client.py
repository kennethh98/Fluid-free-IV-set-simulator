import time
from typing import Optional

import serial
from serial.tools import list_ports


class SerialClient:
    """Handle serial communication with the IV flow firmware."""

    def __init__(self, baudrate: int = 115200, timeout_s: float = 0.1):
        self.baudrate = baudrate
        self.timeout_s = timeout_s
        self.ser: Optional[serial.Serial] = None
        self.port_name: Optional[str] = None

    def is_connected(self) -> bool:
        """Return True if the serial port is currently open."""
        return self.ser is not None and self.ser.is_open

    def disconnect(self):
        """Close the current serial connection."""
        if self.ser is not None:
            try:
                self.ser.close()
            except Exception:
                pass
        self.ser = None
        self.port_name = None

    def connect(self) -> bool:
        """
        Try to find and connect to the correct serial device automatically.

        The method scans available ports, opens each candidate, waits briefly,
        clears the input buffer, and accepts the first port that appears usable.
        """
        self.disconnect()

        ports = list(list_ports.comports())
        if not ports:
            return False

        # Prefer likely USB/serial devices first
        def port_priority(port_info):
            text = f"{port_info.device} {port_info.description} {port_info.hwid}".lower()
            preferred = any(
                keyword in text
                for keyword in ["usb", "uart", "serial", "cp210", "ch340", "ftdi", "silicon labs"]
            )
            return (0 if preferred else 1, port_info.device)

        ports.sort(key=port_priority)

        for port in ports:
            try:
                candidate = serial.Serial(port.device, self.baudrate, timeout=self.timeout_s)
                candidate.dtr = False
                candidate.rts = False
                time.sleep(1.5)
                candidate.reset_input_buffer()

                self.ser = candidate
                self.port_name = port.device
                return True

            except Exception:
                try:
                    candidate.close()
                except Exception:
                    pass
                self.ser = None
                self.port_name = None

        return False

    def send_line(self, text: str):
        """Send a UTF-8 encoded line terminated by newline."""
        if not self.is_connected():
            raise RuntimeError("Serial connection is not available")

        self.ser.write(f"{text}\n".encode("utf-8"))

    def read_available_lines(self) -> list[str]:
        """Read and return all currently available decoded lines."""
        if not self.is_connected():
            return []

        lines: list[str] = []

        try:
            while self.ser.in_waiting > 0:
                raw = self.ser.readline().decode("utf-8", errors="ignore").strip()
                lines.append(raw)
        except Exception:
            self.disconnect()
            raise

        return lines