#include <Arduino.h>
#include <Wire.h>
#include "display.h"
#include "myoptions_4848S040.h"

// Temperature sensors
#include <OneWire.h>
#include <DallasTemperature.h>

// Motor driver
#include <LOLIN_I2C_MOTOR.h>

// PID control
#include <PID_v1.h>

// EEPROM storage
#include <EEPROM.h>

// Color definitions (RGB565)
#define COLOR_BLACK   0x0000
#define COLOR_WHITE   0xFFFF
#define COLOR_RED     0xF800
#define COLOR_GREEN   0x07E0
#define COLOR_BLUE    0x001F
#define COLOR_CYAN    0x07FF
#define COLOR_MAGENTA 0xF81F
#define COLOR_YELLOW  0xFFE0

/* ==============================
   HARDWARE INITIALIZATION
   ============================== */

// Temperature sensors
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);
DeviceAddress sensor_inlet, sensor_outlet;

// Motor driver
LOLIN_I2C_MOTOR motor_driver;

// PID control
double setpoint = DEFAULT_SETPOINT;
double temp_inlet = 0.0, temp_outlet = 0.0;
double temp_avg = 0.0;
double pid_output = 0.0;
double Kp = DEFAULT_KP, Ki = DEFAULT_KI, Kd = DEFAULT_KD;
PID pid_controller(&temp_avg, &pid_output, &setpoint, Kp, Ki, Kd, DIRECT);

// Controller state
bool controller_running = false;  // Start with power off
bool manual_mode = false;

// Timing
unsigned long last_temp_read = 0;
unsigned long last_display_update = 0;
unsigned long last_status_update = 0;
const unsigned long TEMP_READ_INTERVAL = TEMP_SAMPLE_INTERVAL;
const unsigned long DISPLAY_INTERVAL = 200;
const unsigned long STATUS_INTERVAL = 500;  // Show status every 500ms when running

// EEPROM configuration
#define EEPROM_SIZE 256
struct Config {
    float setpoint = DEFAULT_SETPOINT;
    float Kp = DEFAULT_KP;
    float Ki = DEFAULT_KI;
    float Kd = DEFAULT_KD;
    uint32_t magic = 0xC0DEBABE;
} config;

// ==============================
// HARDWARE INITIALIZATION
// ==============================

void init_display() {
    Serial.println("[DISPLAY] Initializing ST7701S RGB display...");
    gfx->begin();  // calls Arduino_4848_Display::begin()
    gfx->setBacklight(true);
    
    // Clear screen
    gfx->fillScreen(COLOR_BLACK);
    
    // Draw startup screen
    gfx->setTextColor(COLOR_WHITE);
    gfx->setTextSize(2);
    gfx->setCursor(50, 200);
    gfx->println("Chamber Controller");
    gfx->setCursor(100, 240);
    gfx->setTextSize(1);
    gfx->println("Initializing...");
    
    Serial.println("[DISPLAY] Display initialized and ready");
}

void init_sensors() {
    Serial.println("[SENSORS] Initializing DS18B20 temperature sensors...");
    sensors.begin();

    int device_count = sensors.getDeviceCount();
    Serial.printf("[SENSORS] Found %d devices on OneWire bus\n", device_count);

    if (device_count >= 2) {
        sensors.getAddress(sensor_inlet, 0);
        sensors.getAddress(sensor_outlet, 1);
        Serial.printf("[SENSORS] Inlet:  %02X%02X%02X%02X%02X%02X%02X%02X\n",
            sensor_inlet[0], sensor_inlet[1], sensor_inlet[2], sensor_inlet[3],
            sensor_inlet[4], sensor_inlet[5], sensor_inlet[6], sensor_inlet[7]);
        Serial.printf("[SENSORS] Outlet: %02X%02X%02X%02X%02X%02X%02X%02X\n",
            sensor_outlet[0], sensor_outlet[1], sensor_outlet[2], sensor_outlet[3],
            sensor_outlet[4], sensor_outlet[5], sensor_outlet[6], sensor_outlet[7]);

        sensors.setResolution(sensor_inlet, 12);
        sensors.setResolution(sensor_outlet, 12);
        sensors.setWaitForConversion(false);
        Serial.println("[SENSORS] Configured for 12-bit resolution");
    } else {
        Serial.printf("[WARN] Only %d sensor(s) found - need 2. Continuing anyway...\n", device_count);
    }
}

void init_motor() {
    Serial.println("[MOTOR] Initializing I2C for HR8833...");
    Wire.setTimeout(1000);  // 1 second timeout
    Wire.begin(I2C_SDA, I2C_SCL, I2C_SPEED);
    
    // Initialize motor driver
    unsigned char status = motor_driver.getInfo();
    if (status == 0) {
        Serial.println("[MOTOR] HR8833 initialized via I2C");
    } else {
        Serial.printf("[MOTOR] WARNING: Motor info status = %d\n", status);
    }
    // Set motor to stop on startup
    motor_driver.changeStatus(MOTOR_CH_A, MOTOR_STATUS_STOP);
}

void init_pid() {
    pid_controller.SetMode(AUTOMATIC);
    pid_controller.SetOutputLimits(TEC_MIN_POWER, TEC_MAX_POWER);
    pid_controller.SetSampleTime(PID_SAMPLE_TIME);
    pid_output = 0.0;  // Initialize with power off
    Serial.println("[PID] Controller initialized (power OFF)");
}

void load_config() {
    EEPROM.begin(EEPROM_SIZE);
    EEPROM.get(0, config);

    if (config.magic == 0xC0DEBABE) {
        setpoint = config.setpoint;
        Kp = config.Kp;
        Ki = config.Ki;
        Kd = config.Kd;
        pid_controller.SetTunings(Kp, Ki, Kd);
        Serial.printf("[CONFIG] Loaded: T=%.1fC, Kp=%.1f, Ki=%.1f, Kd=%.1f\n",
            setpoint, Kp, Ki, Kd);
    } else {
        Serial.println("[CONFIG] No valid config found - using defaults");
    }
}

void save_config() {
    config.setpoint = setpoint;
    config.Kp = Kp;
    config.Ki = Ki;
    config.Kd = Kd;
    EEPROM.put(0, config);
    EEPROM.commit();
    Serial.println("[CONFIG] Saved to EEPROM");
}

// ==============================
// TEC/MOTOR CONTROL
// ==============================

void set_tec_power(int16_t pwm) {
    pwm = constrain(pwm, TEC_MIN_POWER, TEC_MAX_POWER);

    // Set motor power via I2C
    // LOLIN_I2C_MOTOR uses changeStatus() for direction and changeDuty() for PWM
    if (pwm > 0) {
        // Forward (heating)
        motor_driver.changeStatus(MOTOR_CH_A, MOTOR_STATUS_CW);
        // Convert pwm range to duty cycle (0-100%)
        float duty = (float)pwm / TEC_MAX_POWER * 100.0;
        motor_driver.changeDuty(MOTOR_CH_A, duty);
    } else if (pwm < 0) {
        // Reverse (cooling)
        motor_driver.changeStatus(MOTOR_CH_A, MOTOR_STATUS_CCW);
        // Convert pwm range to duty cycle (0-100%)
        float duty = (float)(-pwm) / TEC_MAX_POWER * 100.0;
        motor_driver.changeDuty(MOTOR_CH_A, duty);
    } else {
        // Stop
        motor_driver.changeStatus(MOTOR_CH_A, MOTOR_STATUS_STOP);
        motor_driver.changeDuty(MOTOR_CH_A, 0);
    }

    Serial.printf("[TEC] Motor PWM set to %d (range: %d to %d)\n", pwm, TEC_MIN_POWER, TEC_MAX_POWER);
}

// ==============================
// DISPLAY UPDATE
// ==============================

void draw_status_screen() {
    if (!controller_running && !manual_mode) {
        return;  // Only show when active
    }

    static unsigned long last_update = 0;
    if (millis() - last_update < DISPLAY_INTERVAL) {
        return;
    }
    last_update = millis();

    // Clear display
    gfx->fillScreen(COLOR_BLACK);

    // Draw header
    gfx->setTextColor(COLOR_WHITE);
    gfx->setTextSize(2);
    gfx->setCursor(10, 10);
    gfx->println(controller_running ? "RUNNING" : "MANUAL");

    // Draw temperature section
    gfx->setTextSize(1);
    gfx->setCursor(10, 50);
    gfx->printf("Inlet:  %.1fC\n", temp_inlet);
    gfx->setCursor(10, 70);
    gfx->printf("Outlet: %.1fC\n", temp_outlet);
    gfx->setCursor(10, 90);
    gfx->printf("Avg:    %.1fC\n", temp_avg);

    // Draw setpoint
    gfx->setCursor(10, 130);
    gfx->printf("Target: %.1fC\n", setpoint);

    // Draw PID output
    double pwm_percent = (pid_output / TEC_MAX_POWER) * 100.0;
    gfx->setCursor(10, 170);
    gfx->printf("PWM: %+.1f%% (%.0f)\n", pwm_percent, pid_output);

    // Draw PID gains
    gfx->setTextSize(1);
    gfx->setCursor(10, 210);
    gfx->printf("Kp=%.1f Ki=%.1f Kd=%.1f\n", Kp, Ki, Kd);
}

// ==============================
// SERIAL COMMANDS
// ==============================

void handle_serial_command(String cmd) {
    cmd.toLowerCase();
    cmd.trim();

    if (cmd == "help") {
        Serial.println("\n=== CHAMBER CONTROLLER COMMANDS ===");
        Serial.println("Control:");
        Serial.println("  start      - Start automatic PID control (power ON)");
        Serial.println("  stop       - Stop controller (power OFF)");
        Serial.println("  pwm <val>  - Set manual PWM (-15000 to +15000)");
        Serial.println("Configuration:");
        Serial.println("  status     - Show current status");
        Serial.println("  temp       - Show temperature readings");
        Serial.println("  setpoint <val> - Set target temperature");
        Serial.println("  kp <val>   - Set proportional gain");
        Serial.println("  ki <val>   - Set integral gain");
        Serial.println("  kd <val>   - Set derivative gain");
        Serial.println("  save       - Save config to EEPROM");
        Serial.println("  bl <0/1>   - Control backlight");
        Serial.println("===================================\n");
    }
    else if (cmd == "start") {
        controller_running = true;
        manual_mode = false;
        pid_output = 0.0;
        Serial.println("[START] Automatic PID control enabled (power ON)");
    }
    else if (cmd == "stop") {
        controller_running = false;
        manual_mode = false;
        pid_output = 0.0;
        set_tec_power(0);  // Ensure motor is stopped
        Serial.println("[STOP] Controller disabled (power OFF)");
    }
    else if (cmd.startsWith("pwm ")) {
        double pwm_val = cmd.substring(4).toDouble();
        pid_output = constrain(pwm_val, (double)TEC_MIN_POWER, (double)TEC_MAX_POWER);
        controller_running = false;  // Manual mode disables auto control
        manual_mode = true;
        set_tec_power((int16_t)pid_output);
        double pwm_percent = (pid_output / TEC_MAX_POWER) * 100.0;
        Serial.printf("[MANUAL] PWM set to %.0f (%+.1f%% of max)\n", pid_output, pwm_percent);
    }
    else if (cmd == "status") {
        Serial.println("\n=== CONTROLLER STATUS ===");
        Serial.printf("Mode:      %s\n", controller_running ? "RUNNING (AUTO)" : (manual_mode ? "MANUAL" : "STOPPED"));
        Serial.printf("Temps:     In=%.1fC, Out=%.1fC, Avg=%.1fC\n", temp_inlet, temp_outlet, temp_avg);
        Serial.printf("Setpoint:  %.1fC\n", setpoint);
        double pwm_percent = (pid_output / TEC_MAX_POWER) * 100.0;
        Serial.printf("PID Output: %.0f PWM (%+.1f%% of max)\n", pid_output, pwm_percent);
        Serial.printf("Gains:     Kp=%.1f, Ki=%.1f, Kd=%.1f\n", Kp, Ki, Kd);
        Serial.println("========================\n");
    }
    else if (cmd == "temp") {
        Serial.printf("Inlet:  %.2fC\nOutlet: %.2fC\nAvg:    %.2fC\n\n",
            temp_inlet, temp_outlet, temp_avg);
    }
    else if (cmd.startsWith("setpoint ")) {
        setpoint = cmd.substring(9).toFloat();
        Serial.printf("Setpoint = %.2fC\n\n", setpoint);
    }
    else if (cmd.startsWith("kp ")) {
        Kp = cmd.substring(3).toFloat();
        pid_controller.SetTunings(Kp, Ki, Kd);
        Serial.printf("Kp = %.2f\n\n", Kp);
    }
    else if (cmd.startsWith("ki ")) {
        Ki = cmd.substring(3).toFloat();
        pid_controller.SetTunings(Kp, Ki, Kd);
        Serial.printf("Ki = %.2f\n\n", Ki);
    }
    else if (cmd.startsWith("kd ")) {
        Kd = cmd.substring(3).toFloat();
        pid_controller.SetTunings(Kp, Ki, Kd);
        Serial.printf("Kd = %.2f\n\n", Kd);
    }
    else if (cmd == "save") {
        save_config();
    }
    else if (cmd.startsWith("bl ")) {
        int bl_val = cmd.substring(3).toInt();
        gfx->setBacklight(bl_val != 0);
        Serial.printf("Backlight: %s\n\n", bl_val ? "ON" : "OFF");
    }
    else if (cmd.length() > 0) {
        Serial.println("Unknown command. Type 'help' for available commands.\n");
    }
}

// ==============================
// SETUP & LOOP
// ==============================

void setup() {
    Serial.begin(115200);
    // delay(4000);

    Serial.println("\n\n========================================");
    Serial.println("[SYSTEM] ESP32-4848S040 Chamber Controller");
    Serial.println("========================================");

    Serial.println("[INIT] Initializing display...");
    //init_display();
    Serial.println("[INIT] Display OK");

    Serial.println("[INIT] Initializing sensors...");
    init_sensors();
    Serial.println("[INIT] Sensors OK");

    Serial.println("[INIT] Initializing motor driver...");
    init_motor();
    Serial.println("[INIT] Motor OK");

    Serial.println("[INIT] Initializing PID controller...");
    init_pid();
    Serial.println("[INIT] PID OK");

    Serial.println("[INIT] Loading configuration...");
    load_config();
    Serial.println("[INIT] Config OK");

    Serial.println("\n[SYSTEM] Initialization complete");
    Serial.println("[STATUS] Type 'help' for commands or 'start' to begin");
    Serial.println("[DEFAULT] Power is OFF - send 'start' command to enable\n");
}

void loop() {
    unsigned long now = millis();

    // Handle serial input
    if (Serial.available()) {
        String cmd = Serial.readStringUntil('\n');
        handle_serial_command(cmd);
    }

    // Read temperatures
    if (now - last_temp_read >= TEMP_READ_INTERVAL) {
        last_temp_read = now;
        sensors.requestTemperatures();
        temp_inlet = sensors.getTempC(sensor_inlet);
        temp_outlet = sensors.getTempC(sensor_outlet);
        temp_avg = (temp_inlet + temp_outlet) / 2.0;
    }

    // Update PID controller only if running
    if (controller_running && pid_controller.Compute()) {
        set_tec_power((int16_t)pid_output);
    }

    // Update display
    draw_status_screen();

    // Print status to serial when running
    if (controller_running) {
        if (now - last_status_update >= STATUS_INTERVAL) {
            last_status_update = now;
            double pwm_percent = (pid_output / TEC_MAX_POWER) * 100.0;
            Serial.printf("[RUNNING] T=%.1fC PWM=%+.1f%% (%.0f/%d)\n",
                temp_avg, pwm_percent, pid_output, TEC_MAX_POWER);
        }
    }

    delay(10);  // Prevent watchdog issues
}
