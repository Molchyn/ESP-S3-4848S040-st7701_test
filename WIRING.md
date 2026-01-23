# Wiring and Connection Guide

## ESP32-4848S040C_I Temperature Chamber Controller

### Board Overview

The ESP32-4848S040C_I is an ESP32-S3 development board with:
- Integrated 480x480 ST7701S RGB display
- GT911 capacitive touch controller
- 16MB Flash, 8MB PSRAM
- USB-C programming/power

### Required External Components

1. **2x DS18B20 Temperature Sensors** (TO-92 package)
2. **1x 4.7kΩ Resistor** (OneWire pullup)
3. **1x LOLIN HR8833 I2C Motor Driver Module**
4. **1x TEC1-12706 Thermoelectric Cooler**
5. **Power Supply** for TEC (12V 6A recommended)
6. **Heatsinks** for TEC hot and cold sides
7. **Thermal compound** for TEC mounting
8. **Optional: 4.7kΩ Resistor** for GT911 SCL pullup (if touch doesn't work)

### Display & Touch (Built-in)

The display and touch controller are already connected on the board:

**Display Connections (Internal):**
- RGB data pins, sync signals, and backlight are pre-wired
- No external connections needed

**Touch Connections (Internal):**
- GT911 I2C on GPIO19 (SDA) and GPIO45 (SCL)
- If touch doesn't work, solder 4.7kΩ pullup from GPIO45 to 3.3V

### Temperature Sensors Wiring

**DS18B20 #1 and #2 (Parallel Connection):**

```
                    ESP32-4848S040
                    
DS18B20 #1          GPIO35 ──────┬──── 4.7kΩ ──── 3.3V
  VDD ──────────── 3.3V          │
  GND ──────────── GND           │
  Data ────────────────────────── 

DS18B20 #2
  VDD ──────────── 3.3V
  GND ──────────── GND
  Data ────────────────────────── 
```

**Important Notes:**
- Both sensors share the same data line (GPIO35)
- Only ONE 4.7kΩ pullup resistor needed for the entire bus
- Use twisted pair or shielded cable for long sensor runs
- Maximum bus length: ~100m with proper cabling
- Sensors can be identified by their ROM addresses

**Sensor Placement:**
- **Sensor #1 (Inlet)**: Measures chamber input temperature
- **Sensor #2 (Outlet)**: Measures chamber output temperature
- Secure sensors with heat-shrink tubing or waterproof enclosures
- Ensure good thermal contact with measured medium

### Motor Driver Wiring

**LOLIN HR8833 I2C Motor Driver:**

```
HR8833 Module          ESP32-4848S040
┌─────────────┐
│ VCC    ───────────── 5V (or external TEC PSU)
│ GND    ───────────── GND
│ SDA    ───────────── GPIO36
│ SCL    ───────────── GPIO37
│             │
│ MA+    ─────┼───────┐
│ MA-    ─────┼───┐   │
│ MB+    (not used)   │
│ MB-    (not used)   │
└─────────────┘       │   │
                      │   │
        TEC1-12706    │   │
        ┌───────┐     │   │
        │ +  ──────────   │
        │ -  ──────────────
        └───────┘
```

**Power Supply Options:**

1. **Option A: Separate TEC Power Supply (Recommended)**
   - Connect TEC power supply (12V 6A) to HR8833 VCC and GND
   - Connect ESP32 GND to TEC power supply GND (common ground)
   - ESP32 powered separately via USB-C
   - Advantage: Clean power, no voltage drop issues

2. **Option B: Shared Power Supply**
   - Use single 12V power supply
   - Add DC-DC buck converter (12V → 5V) for ESP32
   - Connect HR8833 VCC to 12V
   - Connect ESP32 5V pin to buck converter output
   - Common GND for all

**Important Notes:**
- TEC can draw 6A at 12V (72W max)
- Use adequate wire gauge (14-16 AWG for TEC power)
- Add heatsinks to BOTH sides of TEC
- Use thermal compound between TEC and heatsinks
- Ensure adequate cooling (fan recommended)

### Complete System Wiring Diagram

```
┌─────────────────────────────────────────────────────────────┐
│                    ESP32-4848S040C_I                        │
│                                                             │
│  Display (ST7701S) ────────── (internal connections)       │
│  Touch (GT911) ───────────────                             │
│                                                             │
│  GPIO35 ──────┬───── 4.7kΩ ──── 3.3V                       │
│               │                                             │
│  GPIO36 ──────┼────────────────────────┐                   │
│  GPIO37 ──────┼────────────────────┐   │                   │
│               │                    │   │                   │
│  3.3V ────────┼──────┐             │   │                   │
│  GND ─────────┼──────┼────────┐    │   │                   │
│               │      │        │    │   │                   │
└───────────────┼──────┼────────┼────┼───┼───────────────────┘
                │      │        │    │   │
    ┌───────────      │        │    │   │
    │ DS18B20 #1      │        │    │   │
    │ Data ────────────        │    │   │
    │ VDD ─────────────────────     │   │
    │ GND ──────────────────────────    │
    └─────────────                      │
                                        │
    ┌───────────                        │
    │ DS18B20 #2                        │
    │ Data ─────────────────────────────│
    │ VDD ──────────────────────────────
    │ GND ───────────────────────────────
    └─────────────                      │
                                    │   │
    ┌───────────────────────────────────────┐
    │      LOLIN HR8833 Motor Driver        │
    │                                       │
    │  SDA ──────────────────────────────────
    │  SCL ────────────────────────────────── 
    │  VCC ───── 12V Power Supply (+)       │
    │  GND ───── 12V Power Supply (-)       │
    │                    │                  │
    │  MA+ ────────┐     │                  │
    │  MA- ─────┐  │     │                  │
    │           │  │     │                  │
    └───────────┼──┼─────┼──────────────────┘
                │  │     │
         ┌──────   │     │
         │  ┌───────     │
         │  │            │
    ┌────────────┐       │
    │ TEC1-12706 │       │
    │    +  ─────────────
    │    -  ──────────────
    │  (with heatsinks)  │
    └────────────────────┘
```

### Power Supply Specifications

**ESP32 Board:**
- Voltage: 5V via USB-C or 5V pin
- Current: ~500mA (display active)
- Power: ~2.5W

**TEC1-12706:**
- Voltage: 12V nominal (5-15V range)
- Current: 0-6A (depending on duty cycle)
- Power: 0-72W max

**Total System:**
- Minimum: 5V 1A (ESP32) + 12V 1A (TEC low power)
- Maximum: 5V 1A (ESP32) + 12V 6A (TEC full power)
- Recommended: Separate supplies for ESP32 and TEC

### Thermal Management

**TEC Installation:**
1. Clean mating surfaces (TEC and heatsinks)
2. Apply thin layer of thermal compound
3. Mount TEC between heatsinks with even pressure
4. Ensure correct polarity (+ for heating, - for cooling, or vice versa)
5. Add cooling fan to hot side heatsink

**Temperature Monitoring:**
- Place inlet sensor before TEC (input side)
- Place outlet sensor after TEC (output side)
- Secure sensors to chamber walls or in fluid stream
- Avoid direct contact with TEC surfaces

### Safety Precautions

1. **Electrical:**
   - Use proper wire gauge for TEC power
   - Insulate all connections
   - Add fuse to TEC power supply (8A recommended)
   - Keep low-voltage (ESP32) and high-power (TEC) wiring separated

2. **Thermal:**
   - Never run TEC without heatsinks
   - Monitor temperatures continuously
   - Implement software temperature limits
   - Add thermal cutoff switch (hardware safety)

3. **Software:**
   - Set maximum setpoint limits in code
   - Implement sensor failure detection
   - Add emergency stop functionality
   - Log temperature data for diagnostics

### Testing Procedure

**Step 1: Sensor Test**
```bash
# Connect only sensors first
# Monitor serial output for sensor detection
# Verify both sensors report reasonable temperatures
```

**Step 2: Motor Test (No TEC)**
```bash
# Connect motor driver without TEC
# Send command: pwm 1000
# Verify motor driver responds (measure voltage at MA+/MA-)
# Send command: stop
```

**Step 3: TEC Test (Low Power)**
```bash
# Connect TEC with heatsinks
# Send command: pwm 3000  (20% power)
# Monitor temperature change
# Feel hot and cold sides
# Send command: stop
```

**Step 4: PID Test**
```bash
# Set conservative gains: kp 50, ki 2, kd 10
# Set low setpoint: setpoint 22
# Send command: start
# Monitor for oscillation
# Tune as needed
```

### Troubleshooting Connection Issues

**No Sensors Detected:**
- Check 4.7kΩ pullup resistor present
- Verify GPIO35 connection
- Test sensor with multimeter (should see ~3.3V on data pin)
- Try single sensor first

**Motor Not Responding:**
- Verify I2C connections on GPIO36/GPIO37
- Check I2C pullup resistors (usually on HR8833 module)
- Use I2C scanner to detect module (should see 0x30)
- Verify module power supply

**Touch Not Working:**
- Check if GPIO45 has external pullup (may be needed)
- Verify I2C communication with GT911
- Try touching screen during boot (some GT911 variants need this)
- Check for I2C address conflict with motor driver

**Display Issues:**
- Built-in display should work out of box
- If blank, check backlight setting (bl 100 command)
- Verify PSRAM is enabled in sdkconfig
- Check USB-C power supply is adequate (2A minimum)

### Pin Summary Table

| Function | GPIO | Direction | Notes |
|----------|------|-----------|-------|
| OneWire Data | 35 | I/O | 4.7kΩ pullup required |
| Motor I2C SDA | 36 | I/O | Internal pullup |
| Motor I2C SCL | 37 | Output | Internal pullup |
| Touch I2C SDA | 19 | I/O | Internal pullup |
| Touch I2C SCL | 45 | Input-only | May need external pullup |
| Backlight | 38 | Output | PWM capable |

### Additional Resources

- [DS18B20 Datasheet](https://www.analog.com/media/en/technical-documentation/data-sheets/DS18B20.pdf)
- [TEC1-12706 Specifications](https://peltiermodules.com/peltier.datasheet/TEC1-12706.pdf)
- [LOLIN HR8833 Documentation](https://www.wemos.cc/en/latest/d1_mini_shield/motor.html)
- [ESP32-S3 Datasheet](https://www.espressif.com/sites/default/files/documentation/esp32-s3_datasheet_en.pdf)

### Revision History

- v1.0 - Initial wiring guide for ESP-IDF implementation
- Pin changes from Arduino version:
  - OneWire: GPIO37 → GPIO35
  - Motor I2C: GPIO19/45 → GPIO36/37
  - Touch I2C: Now using GPIO19/45
