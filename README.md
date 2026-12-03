# Smart Drive Monitoring System

A simple driver-monitoring project that uses a webcam to detect open eyes, closed eyes, or no face. It works on the computer and can also send alerts to a PIC16F877A using UART.

## What It Does

- Watches the driver's eyes with OpenCV and MediaPipe
- Displays the live camera feed and detection state
- Shows alerts on an LCD
- Controls a buzzer and LEDs
- Uses a USB-to-TTL adapter for optional PIC communication

| State | Meaning |
|---|---|
| `0` | Eyes open |
| `1` | Eyes closed |
| `2` | No face detected |

## Hardware

- PIC16F877A
- 16x2 LCD
- Buzzer
- Four hazard LEDs
- Two brake-indicator LEDs
- USB-to-TTL UART adapter
- 5 V regulated PIC supply
- Webcam

The PIC firmware uses a 20 MHz HS oscillator and 9600 baud UART.

| Function | PIC Pin |
|---|---|
| LCD | RD0-RD5 |
| Buzzer | RC0 |
| Hazard LEDs | RB0-RB3 |
| Brake LEDs | RB4-RB5 |
| UART RX | RC7 |

## Alert Stages

| Situation | Response |
|---|---|
| Eyes open | All alerts off |
| Eyes closed: 5 seconds | Buzzer pulses |
| Eyes closed: 10 seconds | Continuous buzzer and blinking hazard LEDs |
| Eyes closed: 15 seconds | Brake LEDs turn on |
| No face detected: 2 seconds | Brake LEDs turn on |

The brake LEDs are only a visual simulation.

## Run the Python Application

1. Install Python 3.10 or newer.
2. Open a terminal in the project folder.

```bash
cd python_app
python -m venv .venv
source .venv/bin/activate
pip install -r requirements.txt
python main.py
```

Press `Q` in the camera window to stop.

To use a specific camera:

```bash
python main.py --camera 1
```

To connect a PIC:

```bash
# Linux
python main.py --port /dev/ttyUSB0

# Windows
python main.py --port COM3
```

The Python application sends only the changed state value (`0`, `1`, or `2`) to the PIC.

## Connect the UART Adapter

| Adapter | PIC |
|---|---|
| TXD | RC7 / UART RX |
| GND | PIC ground |

Share ground between both devices. Confirm that the adapter voltage is compatible with the PIC. Do not use RS-232 voltage levels or connect two 5 V sources together.

## Load the PIC Firmware

1. Open `pic_firmware/Final_project.c` in MikroC PRO for PIC.
2. Select PIC16F877A and configure the 20 MHz HS oscillator.
3. Build and flash the firmware.
4. Start the Python application with the serial port.

## Project Files

- `python_app/main.py` - Webcam detection and UART output
- `python_app/face_landmarker.task` - MediaPipe face model
- `python_app/requirements.txt` - Python dependencies
- `pic_firmware/Final_project.c` - PIC firmware
- `pic_firmware/Final_project.mcppi` - MikroC project

## Safety Note

This is an academic prototype, not a certified vehicle safety system. Do not connect it to real braking or vehicle control systems.
