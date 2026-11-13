# Host tools

Record serial readings as CSV on your computer.
Close the ESP-IDF serial monitor first because only one program can own the port.
Opening the port may reset the board; boot messages are ignored.

From the project root:

```sh
python3 -m venv .venv
source .venv/bin/activate
python -m pip install -r host/requirements.txt
python host/log_readings.py --port /dev/cu.usbserial-0001
```

The logger creates a unique CSV file in `data/raw/`, which Git ignores.
Press Ctrl+C to stop.
Use `--output PATH` to choose a new file; existing files are never overwritten.

Each row contains the computer's UTC receipt timestamp, temperature in Fahrenheit, humidity in percent, numeric climate status, and an error field.
Failed sensor reads produce empty measurement fields and status 3 rather than zero measurements.
Other messages are ignored; gaps in communication do not produce rows.
This tool records output and does not validate sensor accuracy or firmware behavior.

Saved serial logs can also be converted:

```sh
python host/log_readings.py --stdin < saved-serial-log.txt
```
