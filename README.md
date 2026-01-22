# ESP32-4848S040 Chamber Controller

A comprehensive temperature chamber controller combining display, sensor, motor, and PID control functionalities.

## Features

- **ST7701S RGB Display**: 480x480 4.0" IPS LCD display via GFX Library
- **Temperature Monitoring**: 2x DS18B20 temperature sensors (inlet/outlet)
- **Motor Control**: Wemos HR8833 I2C motor driver for TEC/cooling element
- **PID Control**: Automatic temperature regulation with tunable parameters
- **EEPROM Storage**: Persistent configuration storage
- **Serial Interface**: Command-line control and monitoring
- **Real-time Display**: Live temperature and control status visualization

## Hardware Configuration

### Display (ST7701S RGB)
- **Size**: 480x480 pixels, 4.0" IPS LCD
- **Interface**: RGB parallel interface with command SPI
- **Backlight**: GPIO38 (PWM capable)

### Temperature Sensors (DS18B20)
- **Bus**: OneWire on GPIO37
- **Resolution**: 12-bit (0.0625°C)
- **Sensors**: 2x (inlet and outlet)
- **Sample Interval**: 750ms

### Motor Driver (HR8833)
- **Interface**: I2C (0x30)
- **I2C Bus**: GPIO19 (SDA), GPIO45 (SCL)
- **Power Range**: -15000 to +15000 (units depend on library)

### I2C Configuration
- **SDA**: GPIO19
- **SCL**: GPIO45
- **Speed**: 400 kHz

## Pinout Summary

```
Display Pins:
  DE (Data Enable)    : GPIO18
  VSYNC               : GPIO17
  HSYNC               : GPIO16
  PCLK (Pixel Clock)  : GPIO21
  BL (Backlight)      : GPIO38
  Command SPI:
    CS                : GPIO39
    SCK               : GPIO48
    SDA/MOSI          : GPIO47

Display Data Pins (16-bit RGB):
  Red   (R0-R4) : GPIO11,12,13,14,0
  Green (G0-G5) : GPIO8,20,3,46,9,10
  Blue  (B0-B4) : GPIO4,5,6,7,15

Sensors & Control:
  OneWire Bus         : GPIO37
  I2C SDA            : GPIO19
  I2C SCL            : GPIO45
```

## Building and Flashing

### Prerequisites
- PlatformIO installed
- ESP32-S3 DevKit board or ESP32-4848S040 board

### Build
```bash
platformio run -e esp32-s3-devkitc-1
# or for 4848S040 specific:
platformio run -e 4848S040
```

### Upload
```bash
platformio run -t upload -e esp32-s3-devkitc-1
```

### Monitor
```bash
platformio run -t monitor -e esp32-s3-devkitc-1
```

## Serial Commands

### Control
- `start` - Start automatic PID control (power ON)
- `stop` - Stop controller (power OFF)
- `pwm <val>` - Set manual PWM (-15000 to +15000)

### Monitoring
- `status` - Show current controller status
- `temp` - Show current temperature readings
- `bl 0|1` - Control backlight (0=off, 1=on)

### Configuration
- `setpoint <temp>` - Set target temperature (°C)
- `kp <value>` - Set proportional gain
- `ki <value>` - Set integral gain
- `kd <value>` - Set derivative gain
- `save` - Save configuration to EEPROM

### Other
- `help` - Show all available commands

## PID Controller Defaults

- **Setpoint**: 25.0°C
- **Kp (Proportional)**: 100.0
- **Ki (Integral)**: 5.0
- **Kd (Derivative)**: 20.0
- **Sample Time**: 1000ms

## Control Modes

### Automatic Mode
- Enabled with `start` command
- PID controller actively regulates temperature
- Motor receives calculated control output
- Serial output shows control status

### Manual Mode
- Enabled with `pwm <value>` command
- Direct PWM control to motor
- Bypasses PID controller
- Useful for testing and calibration

### Stopped Mode
- Motor is powered off
- No temperature regulation
- Default on startup

## Configuration Storage (EEPROM)

Configuration is stored in EEPROM at address 0 with magic number validation:
- Setpoint temperature
- PID gains (Kp, Ki, Kd)
- 4-byte magic number (0xC0DEBABE)

Use `save` command to persist changes.

## Troubleshooting

### Display not showing anything
- Verify GPIO pins match your hardware
- Check backlight is ON (should see slight glow)
- Ensure GFX Library is installed and compatible version

### Temperature sensors not detected
- Check OneWire bus wiring on GPIO37
- Verify pull-up resistor (~4.7kΩ) is present
- Use `temp` command to see readings

### Motor not responding
- Verify I2C communication on GPIO19/45
- Check HR8833 I2C address (default 0x30)
- Monitor I2C bus with oscilloscope

### Serial communication issues
- Verify USB CDC is enabled (ARDUINO_USB_CDC_ON_BOOT)
- Check baud rate: 115200
- Ensure proper USB cable and driver

## Dependencies

See `platformio.ini` for complete library list:
- moononournation/GFX Library for Arduino
- milesburton/DallasTemperature
- paulstoffregen/OneWire
- br3ttb/Arduino-PID-Library
- wemos/LOLIN_I2C_MOTOR_Library
- me-no-dev/ESPAsyncWebServer
- me-no-dev/AsyncTCP

## Future Enhancements

- [ ] Web dashboard interface
- [ ] Data logging to SD card
- [ ] Touchscreen support (GT911)
- [ ] Multi-zone control
- [ ] Auto-tuning PID parameters
- [ ] Safety interlocks
- [ ] Statistics and reporting

## License

See LICENSE file

## References

- [GFX Library Documentation](https://github.com/moononournation/Arduino_GFX)
- [DallasTemperature Library](https://github.com/milesburton/Arduino-Temperature-Control-Library)
- [PID Library](https://github.com/br3ttb/Arduino-PID-Library)
- [LOLIN I2C Motor Driver](https://github.com/wemos/LOLIN_I2C_MOTOR_Library)
- [OneWire Protocol](https://www.maximintegrated.com/en/design/technical-documents/app-notes/1/120.html)
