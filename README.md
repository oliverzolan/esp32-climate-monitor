# ESP32 Climate Monitor

A USB-powered temperature and humidity monitor built with an ESP32 and a DHT11 sensor.

The planned features are serial output, LED status indicators, a button to acknowledge alerts, and Python tools for recording readings and testing the serial interface.
The project is currently at the initial setup stage.

## Requirements

- ESP32 development board and USB data cable
- DHT11 sensor
- LEDs, resistors, a button, breadboard, and jumper wires
- ESP-IDF v6.1
- Python 3.14
- VS Code with the ESP-IDF extension

## Build

Open this folder in VS Code and use **Terminal > Run Build Task**, or run the following from the project directory:

```sh
bash scripts/idf.sh build
```

Install [ESP-IDF v6.1](https://docs.espressif.com/projects/esp-idf/en/v6.1/esp32/get-started/index.html) separately from this repository.
Run the helper from an activated ESP-IDF terminal, or set the path to your installation's activation script:

```sh
export ESP32_IDF_ACTIVATION="/path/to/activate_idf_v6.1.sh"
bash scripts/idf.sh build
```

For a persistent local setting, put that export in `scripts/env.local.sh`.
This file is ignored by Git.
To check the SDK version:

```sh
bash scripts/idf.sh --version
```

Build output is generated in `build/`.
VS Code tasks and extension recommendations are included.
`.vscode/settings.example.json` contains portable editor defaults; copy it to `.vscode/settings.json` and configure your ESP-IDF installation locally.

## Python tools

```sh
python3 -m venv .venv
source .venv/bin/activate
python -m pip install -r host/requirements.lock
```

List available serial ports with:

```sh
python -m serial.tools.list_ports
```

## Project layout

- `main/`: firmware source
- `components/`: reusable firmware components
- `host/`: Python tools and dependencies
- `tests/`: test cases
- `hardware/`: hardware notes and wiring diagrams
- `docs/`: project notes
- `data/raw/`: captured measurements
- `scripts/`: build and environment helpers
- `.vscode/`: editor settings and tasks

## Hardware

The board is labeled NodeMCU ESP-32S V1.1 and uses a CP2102 USB-to-UART interface.
The initial build target is `esp32`.
Confirm the processor marking and flash settings before the first upload.
Check sensor supply and signal voltages before wiring.

## Development status

The firmware contains an empty `app_main()` entry point.
Sensor acquisition, status logic, and the host tools have not been implemented.
