# ESP32 Bluetooth IMU Mouse

This project turns an ESP32 and a BNO055 IMU into a Bluetooth mouse. You can control your computer's cursor by tilting the device.

## Description

The project uses an ESP32 microcontroller to read orientation data (roll and pitch) from a BNO055 Inertial Measurement Unit (IMU). This data is then used to control the mouse cursor on a computer via Bluetooth Low Energy (BLE). The device emulates a standard HID mouse.

## Features

*   Wireless mouse control via Bluetooth LE.
*   Uses roll and pitch for cursor movement.
*   IMU calibration on startup to set a neutral position.
*   Adjustable sensitivity and movement threshold.

## Hardware Requirements

*   ESP32 development board.
*   DFRobot BNO055 IMU sensor (or compatible).
*   Wires for I2C connection (SDA, SCL, VCC, GND).

## Libraries

*   [DFRobot_BNO055](https://github.com/DFRobot/DFRobot_BNO055)
*   [ESP32-BLE-Mouse](https://github.com/T-vK/ESP32-BLE-Mouse) (patched version might be required)
*   `Wire.h` (standard Arduino library)

## Installation

1.  Connect the BNO055 sensor to the ESP32 via I2C.
    *   SDA to your ESP32's SDA pin.
    *   SCL to your ESP32's SCL pin.
    *   VCC to 3.3V.
    *   GND to GND.
2.  Install the required libraries in your Arduino IDE.
3.  Open the `ESP32-Bluetooth-IMU-Mouse.ino` sketch in the Arduino IDE.
4.  Select your ESP32 board from the Tools menu.
5.  Upload the sketch to your ESP32.

## Usage

1.  After uploading, the ESP32 will start and initialize the BNO055 sensor.
2.  Keep the sensor still on a flat surface for IMU calibration.
3.  The ESP32 will start a BLE server named "Rayeed's Air Mouse".
4.  On your computer, search for Bluetooth devices and connect to "Rayeed's Air Mouse".
5.  Once connected, you can tilt the device to move the mouse cursor.

## Configuration

You can adjust the following parameters in the `.ino` file to change the mouse's behavior:

*   `SENSITIVITY`: Multiplier for the mouse speed.
*   `TRIGGER_THRESHOLD`: The angle (in degrees) at which mouse movement starts.
*   `MAX_SPEED`: The maximum speed of the cursor.
*   `CALIBRATION_SAMPLES`: The number of samples to take for IMU calibration.
*   `POLL_INTERVAL`: The delay (in milliseconds) between sensor readings.
