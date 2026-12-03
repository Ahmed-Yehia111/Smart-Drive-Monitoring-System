# Eye State Camera Test

This project opens a camera, estimates the eye state, shows the video, and prints a number in the terminal. Connecting a PIC is optional.

## Output values

| Value | Meaning |
|---|---|
| `0` | Eyes open |
| `1` | Eyes closed |
| `2` | No face detected |

The program sends one ASCII digit over UART when the state changes. It does not send a newline. The current eye-closure threshold is in `python_app/main.py`: EAR `0.20`. A short blink can briefly appear as state `1`.

## Method 1: Run without a PIC

1. Connect the camera.
2. Open a terminal in the project folder.
3. Run:

   ```bash
   cd python_app
   ../.venv/bin/python main.py
   ```

The camera window and terminal show the state. Press `Q` while the camera window is active to exit. No serial adapter is needed for this test.

## Method 2: Run with a PIC

### Prepare the PIC

1. Open `pic_firmware/Final_project.c` in MikroC PRO for PIC.
2. Select PIC16F877A and set the clock to 20 MHz with the HS oscillator setting.
3. Build the firmware and program the PIC.
4. Power the PIC from a regulated 5 V supply.

The firmware receives each state and controls the LCD, buzzer, and indicator
LEDs. The LCD uses RD0–RD5, the buzzer uses RC0, the four hazard LEDs use
RB0–RB3, and two brake-indicator LEDs use RB4–RB5. For closed eyes, the buzzer
pulses after 5 seconds, sounds continuously and starts blinking the hazard
LEDs (500 ms on/off) after 10 seconds, then turns on the brake-indicator LEDs
after 15 seconds while the hazard LEDs keep blinking. If no person is detected
for 5 seconds, the four hazard LEDs blink (500 ms on/off) and both
brake-indicator LEDs turn on; the buzzer stays off. The brake-indicator LEDs are
for simulation only and do not control vehicle brakes.

### Connect the USB-to-TTL adapter

| USB-to-TTL adapter | PIC16F877A |
|---|---|
| TXD | RC7/RX (pin 26) |
| GND | PIC ground (VSS) |
| RXD | Not needed by this one-way test |

The Python program only transmits; the firmware does not send data back. Do not connect adapter TXD to PIC TX (RC6).

**Check the adapter's logic-voltage specification before wiring.** Use a UART/TTL adapter with a TX output compatible with the PIC input at 5 V. If the adapter only outputs 3.3 V and the PIC does not reliably recognize that as HIGH, use a suitable logic-level shifter. This is a TTL UART connection, not a +/-RS-232 connection.

Power the PIC separately unless you have confirmed the adapter and circuit are designed to power it. Do not connect two 5 V power sources together. The adapter and PIC must share ground.

### Start the Python program

Find the adapter's serial port, then run the program with that port. For example, on Linux:

```bash
cd python_app
../.venv/bin/python main.py --port /dev/ttyUSB0
```

Some adapters appear as `/dev/ttyUSB1` or `/dev/ttyACM0`. On Windows, use the COM port shown in Device Manager, for example:

```powershell
python main.py --port COM3
```

Serial settings are 9600 baud, 8 data bits, no parity, and 1 stop bit (8N1). If the port cannot be opened, close any other program using it and check the port name and permissions.

## What happens during the test

The camera and eye detection run on the computer. The terminal and camera
overlay show the eye state. If a PIC is connected, only a changed state is sent
as one digit (`0`, `1`, or `2`). Without a PIC, the same state is still shown
locally.

To confirm reception, pause in MikroC's debugger and inspect `state` in `main`.
It stores the current state as `0`, `1`, or `2`.

This is an academic test setup, not a certified safety system. Do not connect it to a real vehicle.
# EmbeddedDrive-AI
# Smart-Drive-Monitoring-System
