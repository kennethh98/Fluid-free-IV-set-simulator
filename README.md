# Low-Cost Digital IV Set Simulator

This repository contains the firmware and desktop GUI for a low-cost digital IV set simulator developed for healthcare simulation and training.

The system uses either a time-of-flight (TOF) sensor or a potentiometer to estimate valve position, maps the valve position to a calibrated flow model, and provides both visual drip feedback through LEDs and live monitoring through a Python GUI.

## Features

- Sensor-based control using either:
  - a TOF sensor
  - a potentiometer
- Calibrated flow mapping based on measurements from a physical IV valve
- Visual drip feedback using one or three LEDs
- Live GUI display of:
  - valve position
  - flow rate in mL/min
  - flow rate in mL/h
  - cumulative delivered volume
- GUI controls for:
  - switching between TOF and potentiometer mode
  - pausing cumulative volume tracking
  - resetting cumulative volume

## Repository Structure

```text
include/         Header files for firmware modules
src/             Firmware source files
gui/             Python desktop GUI
docs/            Additional documentation, images, and setup notes
lib/             External or local libraries if needed
test/            Test files
platformio.ini   PlatformIO project configuration
```

## Hardware Overview

The prototype is built around a low-cost embedded setup and currently uses:

- ESP32 Feather
- VL53L0X time-of-flight sensor
- 10k sliding potentiometer
- 1 or 3 LEDs for drip visualization
- Resistors and standard wiring

## Firmware Overview

The firmware reads raw sensor data, maps the selected input to a normalized valve position, converts the valve position to flow rate using a calibrated lookup curve, and drives the LED drip animation.

Main firmware modules:

- `tof_sensor.*`  
  Reads raw data from the VL53L0X sensor

- `pot_sensor.*`  
  Reads raw analog data from the potentiometer

- `input_mapping.*`  
  Maps raw sensor values to a normalized valve position in the range 0.0 to 1.0

- `flow_mapping.*`  
  Converts normalized valve position to flow rate based on calibration data

- `drip_led.*`  
  Controls the LED-based drip visualization

- `main.cpp`  
  Coordinates sensor input, flow estimation, LED updates, and serial output

## Serial Output Format

The firmware sends serial data in the format:

```text
valve_pos,ml_min
```

Where:

- `valve_pos` is the normalized valve position in the range 0.0 to 1.0
- `ml_min` is the calculated flow rate in mL/min

This serial output is used by the desktop GUI.

## GUI Overview

The desktop GUI is written in Python using Tkinter.

It automatically searches for an available serial device, connects to the firmware, reads live data, and displays:

- valve position
- flow rate in mL/min
- flow rate in mL/h
- cumulative delivered volume

The GUI also allows the user to:

- switch between TOF and potentiometer mode
- pause cumulative volume tracking
- reset cumulative volume tracking

## Requirements

### Firmware

- PlatformIO
- ESP32-compatible board support
- required sensor library dependencies

### GUI

Install Python dependencies with:

```bash
pip install -r requirements.txt
```

## Running the Firmware

1. Open the project in VS Code with PlatformIO installed
2. Connect the ESP32 board
3. Build and upload the firmware
4. Open the serial monitor if needed for debugging

## Running the GUI

From the project root, run:

```bash
python gui/main.py
```

The GUI will attempt to detect the correct serial port automatically.

## Calibration

The system uses calibration values stored in `include/config.h`.

These include:

- raw TOF values for fully open and fully closed positions
- raw potentiometer values for fully open and fully closed positions
- LED animation settings
- smoothing parameters
- drip factor for conversion from gtt/min to mL/min

These values should be calibrated for a new setup. 

The flow model is based on measured data from the flowrate using a real IV valve and is implemented in `flow_mapping.cpp`.

## Current Status

This repository contains a functional prototype intended for:

- simulation and training
- concept development
- prototyping and testing
- research documentation

It is not intended for clinical use.

## Future Improvements

Possible future improvements include:

- improved automatic serial device identification
- expanded calibration tools
- support for additional sensor configurations
- enhanced GUI logging and export features
- more detailed hardware documentation in `docs/`

## License

TBD
