# Skills Summary - encoder_stepper_ir Project

## Project Overview
Motor control project for Raspberry Pi with SSD1306 OLED display, featuring stepper motor control with IR sensor detection and automatic limit finding.

## Core Functionalities

### 1. Motor Control with bcm2835
- Raspberry Pi GPIO control for stepper motor driver (A4988)
- Configurable pins: ENABLE, DIR, STEP
- Full-step and half-step modes supported
- Motor initialization and cleanup functions

### 2. Limit Finding (find_limits)
New functionality added to the project:
- Motor rotates in one direction until IR sensor activates (Limit 1)
- Motor rotates in opposite direction until IR sensor activates (Limit 2)
- Returns pair of step counts for both limits
- Configurable max steps search (default: 25000 ≈ 25 seconds at 1ms/step)
- Useful for determining mechanical travel limits

### 3. OLED Display Control
- SSD1306 OLED display via I2C
- Text display of motor status, steps, and limit findings
- Graphical demonstrations and data visualization

### 4. bcm2835 Library Integration
- Direct access to Raspberry Pi GPIO hardware
- Conditional compilation for real hardware vs. simulation mode
- Compilation flags: `-DBCM2835_ENABLED` for real hardware, `-DBCM2835_SIMULATION` for x86 simulation

### 5. Compilation Modes
- **Native RPi**: Compiles with bcm2835 library for real hardware
- **Simulation mode**: Compiles for x86 systems without hardware (useful for development on PCs)

### 6. Project Structure
- `src/engine/StepperMotor.cpp` - Motor control functions
- `src/engine/Device_t.cpp` - Device management and run loop
- `src/oled/` - OLED display driver files
- `include/` - Header files for all modules
- `Makefile` - Build system with native and cross-compilation modes

### 6. Recent Enhancements
- Added `find_limits()` function for automatic limit detection
- Modified `stepper_demo()` to call limit finding routine
- Configured 25000-step max search for approximately 25 seconds per limit
- Updated Makefile to remove `-DBCM2835_SIMULATION` for native compilation
- Added `STEPS_PER_REV = 200` constant definition

### 7. Usage Examples

#### Compile for Raspberry Pi:
```bash
make
make run  # runs with sudo for hardware access
```

#### Compile for simulation (x86):
```bash
make BCM2835_SIMULATION=1
```

### 8. Hardware Requirements
- Raspberry Pi (tested on RPi 2W)
- Stepper motor driver (A4988 or similar)
- IR sensor module
- SSD1306 OLED display (128x64)
- Breadboard and jumper wires

### 9. Key Files
- `src/engine/StepperMotor.cpp` - Motor control implementation
- `src/engine/Device_t.cpp` - Device management and run loop  
- `src/main.cpp` - Entry point
- `include/core/Device_t.hpp` - Device class header
- `include/bcm2835_wrapper.hpp` - bcm2835 wrapper header
- `Makefile` - Build configuration

### 10. Troubleshooting
- Ensure `libbcm2835` is installed on Raspberry Pi
- Use `sudo` for hardware access
- Check GPIO pin connections
- Use `make clean` before recompiling after code changes
