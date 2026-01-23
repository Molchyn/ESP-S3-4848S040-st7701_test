# Quick Start Guide

## ESP32-4848S040C_I Temperature Chamber Controller

### 1. Hardware Assembly

**Required Components:**
- ESP32-4848S040C_I board
- 2x DS18B20 temperature sensors
- 1x 4.7kΩ resistor (OneWire pullup)
- LOLIN HR8833 I2C motor driver
- TEC1-12706 thermoelectric cooler
- 2x Heatsinks for TEC
- 12V power supply for TEC
- Wiring and connectors

**Connections:**
```
DS18B20 sensors → GPIO35 (both on same wire with 4.7kΩ pullup to 3.3V)
HR8833 SDA → GPIO36
HR8833 SCL → GPIO37
TEC → HR8833 motor outputs
```

See WIRING.md for detailed diagrams.

### 2. Software Setup

**Install PlatformIO:**
```bash
# If not already installed:
pip install platformio
```

**Clone and Build:**
```bash
git clone https://github.com/Molchyn/ESP-S3-4848S040-st7701_test.git
cd ESP-S3-4848S040-st7701_test
pio run
```

**Upload to Board:**
```bash
pio run -t upload
```

**Monitor Serial:**
```bash
pio run -t monitor
```

### 3. First Boot

After flashing, you should see:
```
ESP32-4848S040 Chamber Controller
ESP-IDF Version
Initializing NVS...
Initializing display...
Initializing touch...
Initializing temperature sensors...
Found 2 DS18B20 sensor(s)
Initialization complete!
Type 'help' for commands
```

### 4. Testing Sensors

```
temp
```

Expected output:
```
Inlet:  23.50°C
Outlet: 23.75°C
Avg:    23.62°C
```

### 5. Testing Motor (No Load)

```
pwm 3000
```

Motor should activate at 20% power. Check with:
```
status
```

Stop motor:
```
stop
```

### 6. Basic PID Control

Set conservative parameters:
```
kp 50
ki 2
kd 10
setpoint 24
save
start
```

Monitor operation:
```
status
```

### 7. Using Touch UI

The display shows:
- **Top**: Temperature readings and status
- **Middle**: Real-time chart
- **Bottom**: Sliders for tuning, START/STOP/SAVE buttons

Touch and drag sliders to adjust parameters in real-time.

### 8. Web Interface (Optional)

**Enable WiFi:**
Edit `main/main.c`:
```c
#define WIFI_SSID      "YourNetworkName"
#define WIFI_PASSWORD  "YourPassword"
```

Uncomment in main.c:
```c
#ifdef CONFIG_ENABLE_WIFI
wifi_init();
#endif
```

**Access Web UI:**
1. Upload modified code
2. Check serial monitor for IP address
3. Open browser to `http://<IP_ADDRESS>/`

### 9. Saving Configuration

All settings persist automatically when using:
- Touch UI sliders (auto-save)
- Web interface (auto-save)
- Serial `save` command (manual save)

Settings load automatically on next boot.

### 10. Common Commands

```bash
# Start/Stop
start              # Begin PID control
stop               # Stop control

# Monitoring
status             # Full system status
temp               # Current temperatures

# Tuning
setpoint 25        # Set target to 25°C
kp 100             # Set Kp gain
ki 5               # Set Ki gain
kd 20              # Set Kd gain

# Configuration
save               # Save to NVS
load               # Load from NVS

# Display
bl 100             # Set backlight to 100%
bl 50              # Set backlight to 50%

# Help
help               # Show all commands
```

### 11. Troubleshooting Quick Fixes

**No sensors found:**
```bash
# Check pullup resistor on GPIO35
# Verify 3.3V power to sensors
```

**Touch not working:**
```bash
# Add 4.7kΩ pullup from GPIO45 to 3.3V
# Or change SCL to GPIO2 in board_config.h
```

**Motor not responding:**
```bash
# Verify I2C connections GPIO36/37
# Check motor power supply
# Test with: pwm 5000
```

**Display blank:**
```bash
# Send command: bl 100
# Check USB power (need 2A minimum)
```

### 12. Safety Checklist

Before first power-on with TEC:
- [ ] Heatsinks installed on both TEC sides
- [ ] Thermal compound applied
- [ ] TEC polarity correct
- [ ] Power supply rated for 6A minimum
- [ ] Wiring secure and insulated
- [ ] Software temperature limits set
- [ ] Emergency stop accessible

### 13. Performance Tuning

**For fast response:**
- Increase Kp (100-200)
- Increase Kd (20-50)
- Keep Ki low (2-5)

**For stability:**
- Decrease Kp (50-100)
- Decrease Kd (10-20)
- Increase Ki slightly (5-10)

**Monitor for:**
- Oscillation (reduce Kp, increase Kd)
- Steady-state error (increase Ki)
- Overshoot (increase Kd)

### 14. Typical Operating Parameters

**Conservative (Stable):**
```
Kp: 50
Ki: 2
Kd: 10
Setpoint: 25°C
```

**Moderate (Balanced):**
```
Kp: 100
Ki: 5
Kd: 20
Setpoint: 25°C
```

**Aggressive (Fast):**
```
Kp: 200
Ki: 10
Kd: 50
Setpoint: 25°C
```

### 15. Getting Help

**Documentation:**
- README.md - Full user manual
- WIRING.md - Connection diagrams
- board_config.h - Pin definitions

**Serial Diagnostics:**
```bash
# Enable verbose logging
pio run -t monitor -f log_level=verbose
```

**Common Issues:**
- GPIO45 touch issue → Add pullup or change pin
- Sensors not detected → Check pullup resistor
- Motor no response → Verify I2C pins GPIO36/37
- Web not working → Check WiFi credentials

### 16. Next Steps

Once basic operation is verified:
1. Tune PID parameters for your specific chamber
2. Set appropriate temperature limits
3. Configure WiFi for remote monitoring
4. Implement safety interlocks if needed
5. Log data for analysis

---

**Support:** Open issue on GitHub repository
**License:** See LICENSE file
