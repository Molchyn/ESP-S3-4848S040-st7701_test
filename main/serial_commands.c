/**
 * Serial Command Parser Implementation
 */

#include "serial_commands.h"
#include "motor_driver.h"
#include "sensor_driver.h"
#include "pid_controller.h"
#include "nvs_storage.h"
#include "display_driver.h"
#include "esp_log.h"
#include "driver/uart.h"
#include <string.h>
#include <stdlib.h>

static const char *TAG = "serial";

#define CMD_BUFFER_SIZE 256
#define UART_NUM UART_NUM_0

static char cmd_buffer[CMD_BUFFER_SIZE];
static int cmd_pos = 0;

static void print_help(void)
{
    printf("\n=== CHAMBER CONTROLLER COMMANDS ===\n");
    printf("Control:\n");
    printf("  start              - Start automatic PID control\n");
    printf("  stop               - Stop controller\n");
    printf("  pwm <value>        - Set manual PWM (-15000 to +15000)\n");
    printf("\nMonitoring:\n");
    printf("  status             - Show current status\n");
    printf("  temp               - Show temperature readings\n");
    printf("\nConfiguration:\n");
    printf("  setpoint <value>   - Set target temperature (°C)\n");
    printf("  kp <value>         - Set proportional gain\n");
    printf("  ki <value>         - Set integral gain\n");
    printf("  kd <value>         - Set derivative gain\n");
    printf("  save               - Save configuration to NVS\n");
    printf("  load               - Load configuration from NVS\n");
    printf("\nDisplay:\n");
    printf("  bl <0-100>         - Set backlight brightness (0-100%%)\n");
    printf("\nOther:\n");
    printf("  help               - Show this help\n");
    printf("===================================\n\n");
}

static void print_status(void)
{
    float kp, ki, kd;
    pid_get_tuning(&kp, &ki, &kd);
    
    printf("\n=== CONTROLLER STATUS ===\n");
    printf("Mode:      %s\n", pid_is_enabled() ? "RUNNING (AUTO)" : "STOPPED");
    printf("Temps:     In=%.1f°C, Out=%.1f°C, Avg=%.1f°C\n",
           sensors_get_inlet_temp(), sensors_get_outlet_temp(), sensors_get_avg_temp());
    printf("Setpoint:  %.1f°C\n", pid_get_setpoint());
    printf("Motor PWM: %d (%.1f%%)\n", motor_get_power(),
           (motor_get_power() * 100.0f) / 15000.0f);
    printf("PID Gains: Kp=%.2f, Ki=%.2f, Kd=%.2f\n", kp, ki, kd);
    printf("========================\n\n");
}

static void print_temps(void)
{
    printf("Inlet:  %.2f°C\n", sensors_get_inlet_temp());
    printf("Outlet: %.2f°C\n", sensors_get_outlet_temp());
    printf("Avg:    %.2f°C\n\n", sensors_get_avg_temp());
}

static void handle_command(const char *cmd)
{
    char cmd_lower[CMD_BUFFER_SIZE];
    strncpy(cmd_lower, cmd, CMD_BUFFER_SIZE - 1);
    cmd_lower[CMD_BUFFER_SIZE - 1] = '\0';
    
    /* Convert to lowercase */
    for (int i = 0; cmd_lower[i]; i++) {
        if (cmd_lower[i] >= 'A' && cmd_lower[i] <= 'Z') {
            cmd_lower[i] += 32;
        }
    }
    
    /* Trim whitespace */
    char *start = cmd_lower;
    while (*start == ' ' || *start == '\t') start++;
    char *end = start + strlen(start) - 1;
    while (end > start && (*end == ' ' || *end == '\t' || *end == '\n' || *end == '\r')) {
        *end = '\0';
        end--;
    }
    
    if (strlen(start) == 0) {
        return;
    }
    
    /* Parse command */
    if (strcmp(start, "help") == 0) {
        print_help();
    }
    else if (strcmp(start, "start") == 0) {
        pid_set_enabled(true);
        printf("[START] Automatic PID control enabled\n\n");
    }
    else if (strcmp(start, "stop") == 0) {
        pid_set_enabled(false);
        motor_stop();
        printf("[STOP] Controller disabled\n\n");
    }
    else if (strncmp(start, "pwm ", 4) == 0) {
        int16_t pwm = atoi(start + 4);
        pid_set_enabled(false);
        motor_set_power(pwm);
        printf("[MANUAL] PWM set to %d\n\n", pwm);
    }
    else if (strcmp(start, "status") == 0) {
        print_status();
    }
    else if (strcmp(start, "temp") == 0) {
        print_temps();
    }
    else if (strncmp(start, "setpoint ", 9) == 0) {
        float setpoint = atof(start + 9);
        pid_set_setpoint(setpoint);
        nvs_set_setpoint(setpoint);
        printf("Setpoint = %.2f°C\n\n", setpoint);
    }
    else if (strncmp(start, "kp ", 3) == 0) {
        float kp, ki, kd;
        pid_get_tuning(&kp, &ki, &kd);
        kp = atof(start + 3);
        pid_set_tuning(kp, ki, kd);
        nvs_set_pid_params(kp, ki, kd);
        printf("Kp = %.2f\n\n", kp);
    }
    else if (strncmp(start, "ki ", 3) == 0) {
        float kp, ki, kd;
        pid_get_tuning(&kp, &ki, &kd);
        ki = atof(start + 3);
        pid_set_tuning(kp, ki, kd);
        nvs_set_pid_params(kp, ki, kd);
        printf("Ki = %.2f\n\n", ki);
    }
    else if (strncmp(start, "kd ", 3) == 0) {
        float kp, ki, kd;
        pid_get_tuning(&kp, &ki, &kd);
        kd = atof(start + 3);
        pid_set_tuning(kp, ki, kd);
        nvs_set_pid_params(kp, ki, kd);
        printf("Kd = %.2f\n\n", kd);
    }
    else if (strcmp(start, "save") == 0) {
        nvs_save_config();
        printf("Configuration saved\n\n");
    }
    else if (strcmp(start, "load") == 0) {
        if (nvs_load_config() == ESP_OK) {
            float kp, ki, kd;
            nvs_get_pid_params(&kp, &ki, &kd);
            pid_set_tuning(kp, ki, kd);
            pid_set_setpoint(nvs_get_setpoint());
            printf("Configuration loaded\n\n");
        } else {
            printf("Failed to load configuration\n\n");
        }
    }
    else if (strncmp(start, "bl ", 3) == 0) {
        uint8_t brightness = atoi(start + 3);
        display_set_backlight(brightness);
        printf("Backlight set to %d%%\n\n", brightness);
    }
    else {
        printf("Unknown command: '%s'. Type 'help' for available commands.\n\n", start);
    }
}

void serial_commands_init(void)
{
    /* UART already initialized by ESP-IDF, just print banner */
    printf("\n\n========================================\n");
    printf("ESP32-4848S040 Chamber Controller\n");
    printf("ESP-IDF Version\n");
    printf("========================================\n");
    printf("Type 'help' for commands or 'start' to begin\n");
    printf("Power is OFF - send 'start' command to enable\n\n");
}

void serial_commands_process(void)
{
    uint8_t data;
    int len = uart_read_bytes(UART_NUM, &data, 1, 0);
    
    if (len > 0) {
        if (data == '\n' || data == '\r') {
            if (cmd_pos > 0) {
                cmd_buffer[cmd_pos] = '\0';
                handle_command(cmd_buffer);
                cmd_pos = 0;
            }
        } else if (cmd_pos < CMD_BUFFER_SIZE - 1) {
            cmd_buffer[cmd_pos++] = data;
        }
    }
}
