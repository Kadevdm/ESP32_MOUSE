# ESP32 Mouse

A handheld Bluetooth air mouse built with an ESP32 and an MPU6050 gyroscope.

## 1. Component list

- ESP32 (I use a NodeMCU ESP32)
- MPU6050 gyro module
- 3 push buttons

## 2. Software and libraries

Board support: install the **ESP32 board package** (Espressif) in the Arduino IDE.

| Library | Purpose | Install |
| --- | --- | --- |
| `Wire.h` | I2C communication | Built in with the ESP32 core |
| `MPU6050.h` | Reads the MPU6050 gyroscope | Arduino Library Manager (search "MPU6050") |
| `HijelHID_BLEMouse.h` | Bluetooth LE mouse (HID) | Install from its repository (add link here) |

## 3. Pinout and wiring

### MPU6050

| MPU6050 pin | ESP32 pin |
| --- | --- |
| VCC | 3V3 |
| GND | GND |
| SDA | GPIO 21 |
| SCL | GPIO 22 |

### Buttons

Each button connects between its GPIO pin and ground. The sketch uses `INPUT_PULLUP`, so a pressed button reads LOW.

| Button | Pin | Function |
| --- | --- | --- |
| Scroll / calibration | GPIO 17 | Single press toggles scroll mode |
| Left click | GPIO 19 | Sends a left mouse click |
| Right click | GPIO 18 | Sends a right mouse click |

### Onboard LED

| Component | Pin | Function |
| --- | --- | --- |
| Onboard LED | GPIO 2 | On during calibration, off when it finishes |

## 4. Configuration

### Mouse sensitivity and deadzone

These variables are near the top of the sketch under `CONFIGURATION`.

```cpp
const float SENS_X = 10;
const float SENS_Y = 15;
const float SENS_VAL = 0.0001;

const int DEADZONE = 150;
```

| Setting | Default | Explanation |
| --- | --- | --- |
| `SENS_X` | `10` | Horizontal movement sensitivity multiplier |
| `SENS_Y` | `15` | Vertical movement sensitivity multiplier |
| `SENS_VAL` | `0.0001` | Scaling factor |
| `DEADZONE` | `150` | Gyro readings within the deadzone are ignored |

### Calibration

```cpp
const int CALIBRATION_SAMPLES = 1000;
```

The ESP32 calibrates the gyroscope by taking 1000 readings and calculating the average offset for each axis. The offsets are subtracted from subsequent readings to compensate for the sensor's resting bias.

Calibration happens once at startup. Place the device flat and keep it still, as sampling begins after a 3 second delay.

To recalibrate while it is on, press and hold all three buttons together.

The onboard LED turns on during calibration and off when it is complete.

### Axis mapping

```cpp
const bool INVERT_X = true;
const bool INVERT_Y = false;
const bool SWAP_AXES = true;
```

| Setting | Default | Explanation |
| --- | --- | --- |
| `INVERT_X` | `true` | Inverts horizontal movement |
| `INVERT_Y` | `false` | Inverts vertical movement |
| `SWAP_AXES` | `true` | Exchanges the sensor axes used for horizontal and vertical movement |

### Acceleration

```cpp
const float ACCELERATION = 0.5;
const float MAX_ACCELERATION = 3.0;
```

| Setting | Default | Explanation |
| --- | --- | --- |
| `ACCELERATION` | `0.5` | Controls how cursor speed increases with faster motion |
| `MAX_ACCELERATION` | `3.0` | Caps the acceleration |

### Scrolling

```cpp
const float SCROLL_SENSITIVITY = 0.4;
```

- A negative value reverses the scroll direction.
- The closer the value is to 0, the lower the sensitivity.

## 5. Pairing

On startup the ESP32 advertises over Bluetooth as **ESP32**. Pair with it from your computer or phone's Bluetooth settings. Connection and pairing status is printed to the Serial Monitor at 115200 baud.
