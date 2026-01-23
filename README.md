# ESP32-4848S040C_I Temperature Chamber Controller

**ESP-IDF Implementation** for ESP32-S3-4848S040 with comprehensive temperature control system featuring ST7701S display, GT911 touch, dual DS18B20 sensors, and TEC control via HR8833 motor driver.

## Features

- **ST7701S RGB Display**: 480x480 4.0" IPS LCD via ESP-IDF esp_lcd_rgb_panel
- **LVGL Rich UI**: Interactive interface with temperature displays, real-time charts, and touch controls
- **GT911 Touch**: Capacitive touch input for on-screen controls
- **Temperature Monitoring**: 2x DS18B20 sensors (inlet/outlet) with non-blocking OneWire
- **TEC Control**: Bidirectional TEC1-12706 control via LOLIN HR8833 I2C motor driver
- **PID Control**: Automatic temperature regulation with real-time tuning
- **Web Interface**: Full-featured web dashboard with charts and controls
- **Serial Interface**: Plain-text command interface for configuration and monitoring
- **NVS Storage**: Persistent parameter storage with automatic load/save
- **Task-Based Architecture**: Responsive main loop with minimal delays

## Hardware Configuration

### Display (ST7701S RGB Panel)
- **Size**: 480x480 pixels, 4.0" IPS LCD
- **Interface**: RGB parallel interface (16-bit) + SPI command interface
- **Driver**: ESP-IDF esp_lcd_rgb_panel + esp_lcd_panel_io
- **Backlight**: GPIO38 with PWM brightness control

### Touch Controller (GT911)
- **Interface**: I2C
- **I2C Pins**: SDA=GPIO19, SCL=GPIO45
- **I2C Address**: 0x5D (or 0x14)
- **Resolution**: Full 480x480 touch points
- **Note**: GPIO45 is input-only on some ESP32-S3 variants; external pullup may be required

### Temperature Sensors (DS18B20)
- **Bus**: OneWire on GPIO35
- **Resolution**: 12-bit (0.0625°C precision)
- **Sensors**: 2x (inlet and outlet)
- **Implementation**: Non-blocking timer-based conversions
- **Sample Interval**: 750ms (12-bit conversion time)

### Motor Driver (LOLIN HR8833)
- **Interface**: I2C
- **I2C Pins**: SDA=GPIO36, SCL=GPIO37
- **I2C Address**: 0x30
- **Power Range**: -15000 to +15000 (bidirectional)
- **TEC Device**: TEC1-12706 thermoelectric cooler
- **Control**: Direction (CW/CCW) + PWM duty cycle (0-100%)

## Complete Pinout

### Display RGB Interface
```
Command SPI:
  CS    : GPIO39
  SCK   : GPIO48
  MOSI  : GPIO47

RGB Sync Signals:
  DE    : GPIO18 (Data Enable)
  VSYNC : GPIO17 (Vertical Sync)
  HSYNC : GPIO16 (Horizontal Sync)
  PCLK  : GPIO21 (Pixel Clock)

RGB Data (16-bit RGB565):
  Red   (R0-R4): GPIO11, 12, 13, 14, 0
  Green (G0-G5): GPIO8, 20, 3, 46, 9, 10
  Blue  (B0-B4): GPIO4, 5, 6, 7, 15

Backlight:
  BL    : GPIO38
```

### Peripheral I/O
```
Touch (GT911):
  SDA   : GPIO19
  SCL   : GPIO45
  INT   : Not connected (optional)
  RST   : Not connected (optional)

Motor Driver (HR8833):
  SDA   : GPIO36
  SCL   : GPIO37

Temperature Sensors (DS18B20):
  Data  : GPIO35 (with 4.7kΩ pullup to 3.3V)
```

## Building and Flashing

### Prerequisites
- PlatformIO with ESP-IDF framework
- ESP32-S3 board with PSRAM
- USB-C cable for programming/power

### Build
```bash
pio run
```

### Upload
```bash
pio run -t upload
```

### Monitor
```bash
pio run -t monitor
```

### Clean Build
```bash
pio run -t clean
pio run
```

## User Interfaces

### 1. LVGL Touch UI

The main UI displays on the 480x480 screen with touch controls:

**Main Screen:**
- Temperature displays (Inlet, Outlet, Average)
- Target setpoint display
- Motor PWM indicator
- Real-time temperature chart (3 series: inlet, outlet, setpoint)
- Status indicator (RUNNING/STOPPED)

**Touch Controls:**
- **Setpoint Slider**: Adjust target temperature (10-40°C)
- **Kp Slider**: Proportional gain (0-500)
- **Ki Slider**: Integral gain (0-20)
- **Kd Slider**: Derivative gain (0-100)
- **START Button**: Enable PID control
- **STOP Button**: Disable control and stop motor
- **SAVE Button**: Save configuration to NVS

### 2. Serial Commands

Connect via USB serial at 115200 baud:

**Control:**
```
start              - Start automatic PID control
stop               - Stop controller and motor
pwm <value>        - Manual PWM (-15000 to +15000)
```

**Monitoring:**
```
status             - Show complete system status
temp               - Show temperature readings
```

**Configuration:**
```
setpoint <value>   - Set target temperature (°C)
kp <value>         - Set proportional gain
ki <value>         - Set integral gain
kd <value>         - Set derivative gain
save               - Save configuration to NVS
load               - Load configuration from NVS
```

**Display:**
```
bl <0-100>         - Set backlight brightness (0-100%)
```

**Other:**
```
help               - Show all commands
```

### 3. Web Interface

Access via WiFi (configure SSID/password in main.c):

**URL:** `http://<ESP32_IP>/`

**Features:**
- Real-time temperature display
- Live temperature chart (60-second history)
- Interactive sliders for setpoint and PID parameters
- START/STOP/SAVE buttons
- Auto-refresh every 1 second
- REST API endpoints

**API Endpoints:**
- `GET  /api/status` - Get current status (JSON)
- `POST /api/start` - Start PID control
- `POST /api/stop` - Stop control
- `POST /api/save` - Save configuration
- `POST /api/setpoint?v=<value>` - Set setpoint
- `POST /api/kp?v=<value>` - Set Kp
- `POST /api/ki?v=<value>` - Set Ki
- `POST /api/kd?v=<value>` - Set Kd

## PID Controller

### Default Parameters
- **Setpoint**: 25.0°C
- **Kp (Proportional)**: 100.0
- **Ki (Integral)**: 5.0
- **Kd (Derivative)**: 20.0
- **Sample Time**: 1000ms

### Tuning Guide
1. **Start with defaults** - Test system response
2. **Increase Kp** - For faster response (may cause oscillation)
3. **Adjust Ki** - To eliminate steady-state error
4. **Adjust Kd** - To reduce overshoot and oscillation
5. **Save** - Persist settings to NVS

### Control Range
- **Output**: -15000 to +15000
- **Negative values**: Cooling (CCW rotation)
- **Positive values**: Heating (CW rotation)
- **Zero**: Motor stopped

## Configuration Storage (NVS)

Settings are automatically saved to Non-Volatile Storage:
- Setpoint temperature
- PID gains (Kp, Ki, Kd)
- Magic number for validation (0xC0DEBABE)

**Auto-load**: Configuration loads on boot
**Manual save**: Use `save` command or SAVE button
**Reset**: Flash erase will reset to defaults

## Architecture

### Task Structure
- **Main Loop**: Serial command processing
- **Control Task**: PID computation and motor control (1Hz)
- **UI Update Task**: LVGL display updates (5Hz)
- **LVGL Timer Task**: LVGL internal timer (500Hz)
- **Sensor Timer**: Non-blocking temperature conversions (750ms)

### Non-Blocking Design
- Temperature conversions run in timer callbacks
- Main loop has minimal delays (10ms)
- LVGL runs in separate task with mutex protection
- PID computations are time-based, not blocking

## Wiring Guide

### Temperature Sensors
```
DS18B20 #1 (Inlet):
  VDD  → 3.3V
  GND  → GND
  Data → GPIO35 (with 4.7kΩ pullup to 3.3V)

DS18B20 #2 (Outlet):
  VDD  → 3.3V
  GND  → GND
  Data → GPIO35 (parallel with sensor #1)
```

### Motor Driver
```
HR8833 Module:
  VCC → 5V (or motor power supply)
  GND → GND
  SDA → GPIO36
  SCL → GPIO37

Motor Outputs:
  MA+ → TEC1-12706 positive
  MA- → TEC1-12706 negative
```

### Touch Controller
```
GT911 Touch:
  VCC → 3.3V
  GND → GND
  SDA → GPIO19
  SCL → GPIO45 (may need external 4.7kΩ pullup)
```

## Troubleshooting

### Display Issues
- **Blank screen**: Check backlight on GPIO38, verify RGB data pins
- **Garbled display**: Verify pixel clock frequency (12MHz)
- **No response**: Check ST7701S SPI initialization

### Touch Not Working
- **No touch response**: Verify GT911 I2C on GPIO19/45
- **GPIO45 issue**: Add external 4.7kΩ pullup to 3.3V
- **Wrong coordinates**: Check swap_xy, mirror_x, mirror_y settings

### Temperature Sensors
- **No sensors found**: Check OneWire pullup resistor (4.7kΩ)
- **Incorrect readings**: Verify 12-bit resolution, check power
- **Only one sensor**: Check parallel wiring of both sensors

### Motor Control
- **No motor response**: Verify HR8833 I2C on GPIO36/37
- **Wrong direction**: Swap motor wires or invert PWM sign
- **Insufficient power**: Check motor power supply (not ESP32 power)

### WiFi/Web Server
- **Can't connect**: Update SSID/password in main.c
- **No IP address**: Check WiFi credentials and router
- **Web page not loading**: Verify HTTP server started after WiFi connection

## Safety Considerations

1. **Temperature Limits**: Implement software limits for max/min setpoints
2. **Power Supply**: Use adequate power for TEC (may draw several amps)
3. **Heat Dissipation**: Ensure proper heatsink on TEC cold/hot sides
4. **Sensor Validation**: Check for sensor failures (readings < -50°C or > 125°C)
5. **Emergency Stop**: Use STOP command or button to halt operation

## Project Structure

```
.
├── CMakeLists.txt              # Top-level CMake
├── platformio.ini              # PlatformIO config (ESP-IDF)
├── partitions.csv              # Partition table
├── sdkconfig.defaults          # ESP-IDF configuration
├── main/
│   ├── CMakeLists.txt          # Component CMake
│   ├── idf_component.yml       # Dependencies (LVGL, GT911)
│   ├── lv_conf.h               # LVGL configuration
│   ├── board_config.h          # Pin and hardware definitions
│   ├── main.c                  # Application entry point
│   ├── display_driver.[ch]     # ST7701S + LVGL initialization
│   ├── touch_driver.[ch]       # GT911 touch driver
│   ├── sensor_driver.[ch]      # DS18B20 OneWire driver
│   ├── motor_driver.[ch]       # HR8833 I2C motor control
│   ├── pid_controller.[ch]     # PID algorithm
│   ├── nvs_storage.[ch]        # Configuration persistence
│   ├── serial_commands.[ch]    # Serial command parser
│   ├── web_server.[ch]         # HTTP server + REST API
│   └── ui_manager.[ch]         # LVGL UI implementation
└── README.md                   # This file
```

## Dependencies

Managed via `idf_component.yml`:
- **lvgl/lvgl**: v8.3.x (UI library)
- **espressif/esp_lcd_touch_gt911**: v1.0.x (Touch driver)

Built-in ESP-IDF components:
- esp_lcd (RGB panel driver)
- esp_http_server (Web server)
- nvs_flash (Storage)
- driver (I2C, SPI, GPIO, etc.)

## License

See LICENSE file

## References

- [ESP-IDF Programming Guide](https://docs.espressif.com/projects/esp-idf/en/latest/)
- [LVGL Documentation](https://docs.lvgl.io/)
- [ST7701S Datasheet](https://www.displayfuture.com/Display/datasheet/controller/ST7701.pdf)
- [DS18B20 Datasheet](https://www.analog.com/media/en/technical-documentation/data-sheets/DS18B20.pdf)
- [LOLIN I2C Motor Driver](https://github.com/wemos/LOLIN_I2C_MOTOR_Library)
- [GT911 Touch Controller](https://github.com/goodix/gt9xx_driver_generic)

## Pin Change Notes

**Updated from original Arduino implementation:**
- **OneWire**: GPIO37 → GPIO35 (as per requirements)
- **HR8833 I2C**: GPIO19/45 → GPIO36/37 (as per requirements)
- **GT911 Touch**: Uses GPIO19/45 (see board_config.h for rationale)

**GPIO45 Consideration:**
GPIO45 may be input-only on some ESP32-S3 variants. If GT911 touch doesn't work:
1. Add external 4.7kΩ pullup resistor from GPIO45 to 3.3V
2. Or change SCL to GPIO2 or GPIO1 in board_config.h
3. Document the change in your specific hardware setup
