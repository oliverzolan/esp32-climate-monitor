# ESP32 Humidity Monitor

A room temperature and humidity monitor built with an ESP32 and DHT11 sensor.
It shows readings through serial output, LEDs, and a webpage.
I also added code to control a humidifier using a Shelly smart plug.

## Why I built it

I have dry sinuses, so I run a humidifier at night.
I wanted it to turn on and off based on the humidity in my room instead of running all night and using up the water.
This is also a project for learning C and ESP32 firmware development.

## What it does

- Reads temperature and humidity every two seconds
- Uses three LEDs to show the humidity range
- Turns all three LEDs on if the sensor reading fails
- Shows readings on a local webpage
- Can save serial readings to CSV with a Python script
- Has Shelly control code to turn the humidifier on below 45% RH and off at 50% RH

The humidity thresholds have a gap between turning on and off so the humidifier does not keep switching near one value.
The control code also requests OFF if sensor readings fail or stop updating.

## Hardware

- ESP32 development board
- DHT11 sensor
- Three LEDs and resistors
- Breadboard and jumper wires
- Pull-up resistor for the DHT11 DATA pin
- USB cable
- Shelly Plug US Gen4 - still needs testing
