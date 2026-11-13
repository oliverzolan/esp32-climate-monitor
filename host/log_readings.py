"""Capture ESP32 serial readings as CSV; use --stdin for saved logs."""
import argparse
import csv
from datetime import datetime, timezone
from pathlib import Path
import re
import sys

READING = re.compile(r"^Temperature: (-?\d+(?:\.\d+)?) F \| Humidity: (\d+(?:\.\d+)?) %RH \| Status: ([0-3])$")
FIELDS = ["timestamp_utc", "temperature_f", "humidity_pct", "status", "error"]


def parse_line(line):
    line = line.strip()
    match = READING.fullmatch(line)
    if match:
        temperature, humidity, status = match.groups()
        return dict(temperature_f=temperature, humidity_pct=humidity,
                    status=status, error="")
    prefix = "DHT11 read failed: "
    if line.startswith(prefix):
        return dict(temperature_f="", humidity_pct="", status="3",
                    error=line[len(prefix):])
    return None


def capture(lines, output):
    writer = csv.DictWriter(output, fieldnames=FIELDS)
    writer.writeheader()
    output.flush()
    for line in lines:
        row = parse_line(line)
        if row is None:
            continue
        row["timestamp_utc"] = datetime.now(timezone.utc).isoformat()
        writer.writerow(row)
        output.flush()
        print("Recorded:", row, file=sys.stderr)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    source = parser.add_mutually_exclusive_group(required=True)
    source.add_argument("--port", help="ESP32 serial port")
    source.add_argument("--stdin", action="store_true", help="Read a saved log from standard input")
    parser.add_argument("--baud", type=int, default=115200)
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    output_path = args.output or Path("data/raw") / datetime.now(timezone.utc).strftime("readings-%Y%m%dT%H%M%S%fZ.csv")
    output_path.parent.mkdir(parents=True, exist_ok=True)
    try:
        with output_path.open("x", newline="") as output:
            print(f"Logging to {output_path}. Press Ctrl+C to stop.", file=sys.stderr)
            if args.stdin:
                capture(sys.stdin, output)
            else:
                try:
                    import serial
                except ImportError:
                    parser.exit(1, "Install dependencies: python -m pip install -r host/requirements.txt\n")
                with serial.Serial(args.port, args.baud, timeout=1, exclusive=True) as device:
                    lines = iter(lambda: device.readline().decode("utf-8", errors="replace"), None)
                    capture(lines, output)
    except KeyboardInterrupt:
        print("Logging stopped.", file=sys.stderr)
    except Exception as error:
        parser.exit(1, f"Logging failed: {error}\n")


if __name__ == "__main__":
    main()
