# MQTT IoT Device Monitor

## Overview

MQTT IoT Device Monitor is a C application that monitors IoT devices by receiving telemetry data through the MQTT protocol.

The application connects to an MQTT broker, receives telemetry messages, validates JSON data, maintains the latest information about multiple devices, detects abnormal values, and publishes alerts when predefined thresholds are exceeded.

A Python-based MQTT simulator is included for testing purposes.

## Features

- MQTT communication using the Eclipse Mosquitto library.
- JSON parsing and validation using cJSON.
- Monitoring multiple IoT devices.
- Temperature, humidity, and battery monitoring.
- Automatic alert detection and MQTT alert publishing.
- Automatic reconnection after connection loss.
- Configurable MQTT broker hostname and port.
- Optional logging to a file.
- Graceful shutdown using Ctrl+C.
- Python MQTT simulator for testing.

## Requirements

The application was developed and tested on Ubuntu Linux.

Required dependencies:

- GCC
- Make
- Eclipse Mosquitto
- libmosquitto development library
- cJSON development library
- Python 3 (for the simulator)
- Python virtual environment support
- paho-mqtt Python package (for the simulator)

### Install dependencies

```bash
sudo apt update
sudo apt install build-essential make mosquitto mosquitto-clients libmosquitto-dev libcjson-dev python3-full python3-venv
```

## Build

Clone the repository:

```bash
git clone https://github.com/EdgarasPasiusis/iot-device-monitor.git
cd iot-device-monitor
```

Compile the application:

```bash
make
```

The executable file `iot_monitor` will be created in the project directory.

To remove the compiled executable:

```bash
make clean
```

## Usage

Start the application with default settings:

```bash
./iot_monitor
```

### Command-line options

| Option | Description |
|---|---|
| `-H HOST` | MQTT broker hostname (default: localhost) |
| `-P PORT` | MQTT broker port (default: 1883) |
| `-o FILE` | Save telemetry and alerts to a log file |
| `-h` | Display help information |

Examples:

```bash
./iot_monitor -H localhost -P 1883
```

Run the application with logging enabled:

```bash
./iot_monitor -o monitor.log
```

Use a custom broker and log file:

```bash
./iot_monitor -H 192.168.1.100 -P 1883 -o monitor.log
```

## MQTT Topics

The application subscribes to:

```text
iot/devices/+/telemetry
```

Telemetry messages are published by individual devices using topics such as:

```text
iot/devices/sensor_01/telemetry
iot/devices/sensor_02/telemetry
```

When an alert is detected, the application publishes a message to:

```text
iot/devices/<device_id>/alert
```

## Telemetry Message Format

The application expects JSON messages containing the following fields:

```json
{
    "device_id": "sensor_01",
    "temperature": 25.5,
    "humidity": 60,
    "battery": 85,
    "timestamp": 1794301200
}
```

The application validates incoming JSON messages before processing them.

Invalid or malformed messages are rejected without terminating the application.

## Alert Thresholds

The application monitors three conditions:

| Parameter | Alert condition | Alert type |
|---|---|---|
| Temperature | Above 30 °C | HIGH_TEMPERATURE |
| Humidity | Above 80% | HIGH_HUMIDITY |
| Battery | Below 20% | LOW_BATTERY |

Example alert message:

```json
{
    "device_id": "sensor_01",
    "alert": "HIGH_TEMPERATURE",
    "value": 35.5,
    "timestamp": 1794301200
}
```

Alerts are printed to the terminal and published to the corresponding MQTT alert topic.

## Running the MQTT Broker

Start the Mosquitto broker:

```bash
sudo systemctl enable --now mosquitto
```

Check its status:

```bash
sudo systemctl status mosquitto
```

## Testing with the Python Simulator

A Python simulator is included to generate telemetry messages from multiple simulated IoT devices.

Create and activate a virtual environment:

```bash
python3 -m venv venv
source venv/bin/activate
```

Install the required Python package:

```bash
pip install "paho-mqtt>=2.0"
```

Start the simulator in a separate terminal:

```bash
python mqtt_simulator.py
```

Start the C application in another terminal:

```bash
./iot_monitor -o monitor.log
```

To monitor published alerts, open another terminal and run:

```bash
mosquitto_sub -h localhost -t 'iot/devices/+/alert' -v
```

To stop the application or simulator, press Ctrl+C.

Deactivate the Python virtual environment when finished:

```bash
deactivate
```

## Logging

When the `-o` option is provided, the application saves received telemetry messages and published alerts to the specified log file.

Example:

```bash
./iot_monitor -o monitor.log
```

## Connection Handling

The application detects MQTT connection loss and attempts to reconnect automatically.

After a successful reconnection, it subscribes to the telemetry topic again and continues processing incoming messages.

## Graceful Shutdown

Press Ctrl+C to stop the application.

The application performs a graceful shutdown by disconnecting from the MQTT broker, stopping the MQTT network loop, releasing resources, and closing the log file if one is open.

## Known Limitations

- Device information is stored in memory and is not persistent between application restarts.
- Alert messages may be published repeatedly while a device continues to exceed a threshold.
- The application currently uses predefined alert thresholds.
- The Python simulator is intended for testing and development purposes.

## Author

Developed by Edgaras as a practical C programming assignment for Teltonika.