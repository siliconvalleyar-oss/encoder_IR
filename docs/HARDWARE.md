# Hardware Documentation - encoder_stepper_ir Project

## Overview
This project interfaces with stepper motors and sensors using a Raspberry Pi 2W board. The system controls a stepper motor via the A4988 driver and reads an IR sensor, while displaying information on an SSD1306 OLED display.

## Hardware Components

### 1. Raspberry Pi 2W
- Single-board computer running Raspberry Pi OS
- GPIO header for general-purpose input/output
- Requires `libbcm2835` library for GPIO access
- Operating voltage: 3.3V GPIO levels

### 2. Stepper Motor Driver (A4988)
- Stepper motor driver module controlling the NEMA 17 motor
- Motor connections:
  - **ENABLE** (Enable): GPIO 26 (active LOW - LOW enables motor)
  - **DIR** (Direction): GPIO 21 (HIGH = one direction, LOW = opposite)
  - **STEP** (Step pulse): GPIO 20 (pulse generates motor step)
- Motor specifications:
  - NEMA 17 unipolar/bipolar motor
  - 200 steps per revolution (1.8° per step)
  - Microstepping support (1, 2, 4, 8, 16, 32 settings)
- Power supply: External 5V-12V supply recommended
- Current consumption: ~500mA per phase typical

### 3. IR Sensor (Infrared)
- Optical sensor detecting objects/obstacles
- Connection: GPIO 20 (also serves as IR input)
- Logic: HIGH = object passing, LOW = no object
- Wiring:
  - Connected to GPIO 20 (also labeled as GPIO20)
- Operating voltage: 3.3V-5V compatible

### 3. SSD1306 OLED Display
- 1.3 inch monochrome LCD display
- I2C interface connection
- Display specifications:
  - Resolution: 128x64 pixels
  - Colors: White on black (or black on white)
  - I2C Address: Typically 0x3C or 0x3D
  - Communication: I2C bus (GPIO 2/SDA, GPIO 3/SCL)
- Wiring:
  - VCC: 3.3V power
  - GND: Ground
  - SDA: GPIO 2 (data line)
  - SCL: GPIO 1 (clock line)

### 4. Power Supply
- **Raspberry Pi**: Powered via micro-USB or USB-C (5V, ~1A minimum)
- **Motor Driver**: External 5V-12V power supply recommended
- **OLED Display**: Powered from Raspberry Pi 3.3V rail
- **Current consumption**:
  - Raspberry Pi: ~200-300mA
  - Stepper motor: ~500mA per phase
  - OLED display: ~20mA

### 5. Wiring Diagram

#### GPIO Pinout (Raspberry Pi 2W):
```
GPIO numbering (BCM):
GPIO 2  -  SDA (I2C data)
GPIO 3  -  SCL (I2C clock)
GPIO 20 -  IR sensor input
GPIO 21 -  DIR (motor direction)
GPIO 21 -  Also functions as SDA alternate
GPIO 26 -  ENABLE (motor enable)
```

#### Motor Driver Connections:
```
A4988 Driver -> Raspberry Pi:
  VCC -> 5V power supply
  GND -> GND
  ENA  -> GPIO 26 (ENABLE)
  DI   -> GPIO 21 (DIR)
  CSP  -> not connected (default full step)
  CST  -> not connected (default full step)
  RST  -> not connected (auto-reset)
  SLPD -> not connected (default enabled)

Stepper Motor -> A4988 Driver:
  Coil A1 -> Motor winding A1
  Coil A2 -> Motor winding A2
  Coil B1 -> Motor winding B1
  Coil B2 -> Motor winding B2

IR Sensor -> A4988 / Raspberry Pi:
  Signal pin -> GPIO 20 (or directly to Raspberry Pi GPIO 20)
  VCC -> 3.3V or 5V (depending on sensor)
  GND -> GND

OLED Display -> Raspberry Pi:
  VCC -> 3.3V
  GND -> GND
  SDA -> GPIO 2
  SCL -> GPIO 1
```

### 6. Software Configuration
- **Library**: `libbcm2835` for GPIO access
- **Compilation flags**:
  - `-DBCM2835_ENABLED` - Use real hardware
  - `-DBCM2835_SIMULATION` - Use simulation mode (x86)
- **Makefile targets**:
  - `make` - Native compilation for Raspberry Pi
  - `make BCM2835_SIMULATION=1` - Simulation mode for x86
  - `make run` - Execute with sudo (hardware access required)
  - `make clean` - Clean build artifacts

### 6. Wiring Checklist
#### Before powering on:
- [ ] Raspberry Pi powered off
- [ ] All connections verified
- [ ] Motor driver powered from external supply
- [ ] IR sensor properly connected
- [ ] OLED display connected

#### After powering on:
- [ ] Raspberry Pi boots successfully
- [ ] No smoke or unusual heat
- [ ] GPIO pins at expected levels
- [ ] Motor driver indicator LEDs (if present)

### 7. Troubleshooting

#### Common issues:
- **Motor doesn't move**: Check ENABLE pin state, power supply
- **Motor moves erratically**: Check DIR pin, microstepping settings
- **IR sensor not reading**: Check connections, sensor orientation
- **OLED display blank**: Check I2C connections, contrast settings
- **Random reboots**: Check power supply adequacy

#### Error indicators:
- `bcm2835_init failed` - Library not installed or wrong GPIO
- `I2C bus error` - Check I2C connections and address
- `Motor stalled` - Check load, microstepping settings
- `IR not triggering` - Check sensor alignment, sensitivity

### 8. Safety Notes
- **Never** connect motor driver directly to Raspberry Pi 5V without level shifting
- **Always** use external power supply for motor driver
- **Never** exceed motor rated current
- **Ensure** proper grounding between all devices
- **Test** in safe environment before critical applications

### 8. Expansion possibilities
- Add limit switches for mechanical endstops
- Add encoders for position feedback
- Add speed control potentiometer
- Add Bluetooth/WiFi control
- Add web interface for remote control
- Add data logging for motor performance

### Revision History
- **v1.0** - Initial implementation with basic motor control
- **v1.1** - Added limit finding functionality (find_limits)
- **v1.2** - Added OLED display support
- **v1.3** - Added IR sensor integration
- **v1.4** - Optimized for Raspberry Pi 2W

---

*Document generated from encoder_stepper_ir project*
*Last updated: December 2026*
*Maintainer: encoder_stepper_ir project*
