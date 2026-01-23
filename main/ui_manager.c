/**
 * UI Manager Implementation with LVGL
 * Rich UI with temperature displays, charts, and touch controls
 */

#include "ui_manager.h"
#include "sensor_driver.h"
#include "motor_driver.h"
#include "pid_controller.h"
#include "nvs_storage.h"
#include "esp_log.h"

static const char *TAG = "ui";

extern bool lvgl_lock(int timeout_ms);
extern void lvgl_unlock(void);

/* UI Elements */
static lv_obj_t *screen_main;
static lv_obj_t *label_inlet_temp;
static lv_obj_t *label_outlet_temp;
static lv_obj_t *label_avg_temp;
static lv_obj_t *label_setpoint;
static lv_obj_t *label_motor_power;
static lv_obj_t *label_status;
static lv_obj_t *chart_temp;
static lv_chart_series_t *series_inlet;
static lv_chart_series_t *series_outlet;
static lv_chart_series_t *series_setpoint;
static lv_obj_t *slider_setpoint;
static lv_obj_t *slider_kp;
static lv_obj_t *slider_ki;
static lv_obj_t *slider_kd;
static lv_obj_t *btn_start;
static lv_obj_t *btn_stop;
static lv_obj_t *btn_save;

/* Button callbacks */
static void btn_start_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED) {
        pid_set_enabled(true);
        ESP_LOGI(TAG, "Start button clicked");
    }
}

static void btn_stop_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED) {
        pid_set_enabled(false);
        motor_stop();
        ESP_LOGI(TAG, "Stop button clicked");
    }
}

static void btn_save_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_CLICKED) {
        nvs_save_config();
        ESP_LOGI(TAG, "Save button clicked");
    }
}

/* Slider callbacks */
static void slider_setpoint_cb(lv_event_t *e)
{
    lv_obj_t *slider = lv_event_get_target(e);
    int32_t value = lv_slider_get_value(slider);
    float setpoint = (float)value / 10.0f;
    pid_set_setpoint(setpoint);
    nvs_set_setpoint(setpoint);
}

static void slider_kp_cb(lv_event_t *e)
{
    lv_obj_t *slider = lv_event_get_target(e);
    int32_t value = lv_slider_get_value(slider);
    float kp, ki, kd;
    pid_get_tuning(&kp, &ki, &kd);
    kp = (float)value;
    pid_set_tuning(kp, ki, kd);
    nvs_set_pid_params(kp, ki, kd);
}

static void slider_ki_cb(lv_event_t *e)
{
    lv_obj_t *slider = lv_event_get_target(e);
    int32_t value = lv_slider_get_value(slider);
    float kp, ki, kd;
    pid_get_tuning(&kp, &ki, &kd);
    ki = (float)value / 10.0f;
    pid_set_tuning(kp, ki, kd);
    nvs_set_pid_params(kp, ki, kd);
}

static void slider_kd_cb(lv_event_t *e)
{
    lv_obj_t *slider = lv_event_get_target(e);
    int32_t value = lv_slider_get_value(slider);
    float kp, ki, kd;
    pid_get_tuning(&kp, &ki, &kd);
    kd = (float)value;
    pid_set_tuning(kp, ki, kd);
    nvs_set_pid_params(kp, ki, kd);
}

void ui_init(void)
{
    ESP_LOGI(TAG, "Initializing UI");
    
    if (!lvgl_lock(1000)) {
        ESP_LOGE(TAG, "Failed to lock LVGL");
        return;
    }
    
    screen_main = lv_scr_act();
    
    /* Title */
    lv_obj_t *label_title = lv_label_create(screen_main);
    lv_label_set_text(label_title, "Chamber Controller");
    lv_obj_set_style_text_font(label_title, &lv_font_montserrat_20, 0);
    lv_obj_align(label_title, LV_ALIGN_TOP_MID, 0, 5);
    
    /* Temperature Display Section */
    lv_obj_t *panel_temps = lv_obj_create(screen_main);
    lv_obj_set_size(panel_temps, 220, 140);
    lv_obj_set_pos(panel_temps, 10, 35);
    
    label_inlet_temp = lv_label_create(panel_temps);
    lv_label_set_text(label_inlet_temp, "Inlet: --.-C");
    lv_obj_align(label_inlet_temp, LV_ALIGN_TOP_LEFT, 5, 5);
    
    label_outlet_temp = lv_label_create(panel_temps);
    lv_label_set_text(label_outlet_temp, "Outlet: --.-C");
    lv_obj_align(label_outlet_temp, LV_ALIGN_TOP_LEFT, 5, 30);
    
    label_avg_temp = lv_label_create(panel_temps);
    lv_label_set_text(label_avg_temp, "Avg: --.-C");
    lv_obj_set_style_text_font(label_avg_temp, &lv_font_montserrat_16, 0);
    lv_obj_align(label_avg_temp, LV_ALIGN_TOP_LEFT, 5, 60);
    
    label_setpoint = lv_label_create(panel_temps);
    lv_label_set_text(label_setpoint, "Target: 25.0C");
    lv_obj_align(label_setpoint, LV_ALIGN_TOP_LEFT, 5, 90);
    
    label_motor_power = lv_label_create(panel_temps);
    lv_label_set_text(label_motor_power, "PWM: 0 (0%)");
    lv_obj_align(label_motor_power, LV_ALIGN_TOP_LEFT, 5, 115);
    
    /* Status */
    label_status = lv_label_create(screen_main);
    lv_label_set_text(label_status, "STOPPED");
    lv_obj_set_style_text_font(label_status, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(label_status, lv_palette_main(LV_PALETTE_RED), 0);
    lv_obj_align(label_status, LV_ALIGN_TOP_RIGHT, -10, 35);
    
    /* Temperature Chart */
    chart_temp = lv_chart_create(screen_main);
    lv_obj_set_size(chart_temp, 460, 150);
    lv_obj_align(chart_temp, LV_ALIGN_TOP_MID, 0, 180);
    lv_chart_set_type(chart_temp, LV_CHART_TYPE_LINE);
    lv_chart_set_point_count(chart_temp, 60);
    lv_chart_set_range(chart_temp, LV_CHART_AXIS_PRIMARY_Y, 0, 50);
    
    series_inlet = lv_chart_add_series(chart_temp, lv_palette_main(LV_PALETTE_RED), LV_CHART_AXIS_PRIMARY_Y);
    series_outlet = lv_chart_add_series(chart_temp, lv_palette_main(LV_PALETTE_BLUE), LV_CHART_AXIS_PRIMARY_Y);
    series_setpoint = lv_chart_add_series(chart_temp, lv_palette_main(LV_PALETTE_GREEN), LV_CHART_AXIS_PRIMARY_Y);
    
    /* Control Sliders */
    int slider_y = 340;
    
    /* Setpoint Slider */
    lv_obj_t *label_sp = lv_label_create(screen_main);
    lv_label_set_text(label_sp, "Setpoint");
    lv_obj_set_pos(label_sp, 10, slider_y);
    
    slider_setpoint = lv_slider_create(screen_main);
    lv_slider_set_range(slider_setpoint, 100, 400);  // 10.0 to 40.0 C
    lv_slider_set_value(slider_setpoint, 250, LV_ANIM_OFF);  // 25.0 C
    lv_obj_set_size(slider_setpoint, 200, 10);
    lv_obj_set_pos(slider_setpoint, 100, slider_y + 5);
    lv_obj_add_event_cb(slider_setpoint, slider_setpoint_cb, LV_EVENT_VALUE_CHANGED, NULL);
    
    slider_y += 25;
    
    /* Kp Slider */
    lv_obj_t *label_kp = lv_label_create(screen_main);
    lv_label_set_text(label_kp, "Kp");
    lv_obj_set_pos(label_kp, 10, slider_y);
    
    slider_kp = lv_slider_create(screen_main);
    lv_slider_set_range(slider_kp, 0, 500);
    lv_slider_set_value(slider_kp, 100, LV_ANIM_OFF);
    lv_obj_set_size(slider_kp, 200, 10);
    lv_obj_set_pos(slider_kp, 100, slider_y + 5);
    lv_obj_add_event_cb(slider_kp, slider_kp_cb, LV_EVENT_VALUE_CHANGED, NULL);
    
    slider_y += 25;
    
    /* Ki Slider */
    lv_obj_t *label_ki = lv_label_create(screen_main);
    lv_label_set_text(label_ki, "Ki");
    lv_obj_set_pos(label_ki, 10, slider_y);
    
    slider_ki = lv_slider_create(screen_main);
    lv_slider_set_range(slider_ki, 0, 200);
    lv_slider_set_value(slider_ki, 50, LV_ANIM_OFF);
    lv_obj_set_size(slider_ki, 200, 10);
    lv_obj_set_pos(slider_ki, 100, slider_y + 5);
    lv_obj_add_event_cb(slider_ki, slider_ki_cb, LV_EVENT_VALUE_CHANGED, NULL);
    
    slider_y += 25;
    
    /* Kd Slider */
    lv_obj_t *label_kd = lv_label_create(screen_main);
    lv_label_set_text(label_kd, "Kd");
    lv_obj_set_pos(label_kd, 10, slider_y);
    
    slider_kd = lv_slider_create(screen_main);
    lv_slider_set_range(slider_kd, 0, 100);
    lv_slider_set_value(slider_kd, 20, LV_ANIM_OFF);
    lv_obj_set_size(slider_kd, 200, 10);
    lv_obj_set_pos(slider_kd, 100, slider_y + 5);
    lv_obj_add_event_cb(slider_kd, slider_kd_cb, LV_EVENT_VALUE_CHANGED, NULL);
    
    /* Control Buttons */
    btn_start = lv_btn_create(screen_main);
    lv_obj_set_size(btn_start, 100, 40);
    lv_obj_align(btn_start, LV_ALIGN_BOTTOM_LEFT, 10, -10);
    lv_obj_add_event_cb(btn_start, btn_start_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *label_btn_start = lv_label_create(btn_start);
    lv_label_set_text(label_btn_start, "START");
    lv_obj_center(label_btn_start);
    lv_obj_set_style_bg_color(btn_start, lv_palette_main(LV_PALETTE_GREEN), 0);
    
    btn_stop = lv_btn_create(screen_main);
    lv_obj_set_size(btn_stop, 100, 40);
    lv_obj_align(btn_stop, LV_ALIGN_BOTTOM_MID, -50, -10);
    lv_obj_add_event_cb(btn_stop, btn_stop_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *label_btn_stop = lv_label_create(btn_stop);
    lv_label_set_text(label_btn_stop, "STOP");
    lv_obj_center(label_btn_stop);
    lv_obj_set_style_bg_color(btn_stop, lv_palette_main(LV_PALETTE_RED), 0);
    
    btn_save = lv_btn_create(screen_main);
    lv_obj_set_size(btn_save, 100, 40);
    lv_obj_align(btn_save, LV_ALIGN_BOTTOM_RIGHT, -10, -10);
    lv_obj_add_event_cb(btn_save, btn_save_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *label_btn_save = lv_label_create(btn_save);
    lv_label_set_text(label_btn_save, "SAVE");
    lv_obj_center(label_btn_save);
    lv_obj_set_style_bg_color(btn_save, lv_palette_main(LV_PALETTE_BLUE), 0);
    
    lvgl_unlock();
    
    ESP_LOGI(TAG, "UI initialized");
}

void ui_update(void)
{
    if (!lvgl_lock(100)) {
        return;
    }
    
    /* Update temperature labels */
    lv_label_set_text_fmt(label_inlet_temp, "Inlet: %.1fC", sensors_get_inlet_temp());
    lv_label_set_text_fmt(label_outlet_temp, "Outlet: %.1fC", sensors_get_outlet_temp());
    lv_label_set_text_fmt(label_avg_temp, "Avg: %.1fC", sensors_get_avg_temp());
    lv_label_set_text_fmt(label_setpoint, "Target: %.1fC", pid_get_setpoint());
    
    int16_t power = motor_get_power();
    float power_pct = (power * 100.0f) / 15000.0f;
    lv_label_set_text_fmt(label_motor_power, "PWM: %d (%.1f%%)", power, power_pct);
    
    /* Update status */
    if (pid_is_enabled()) {
        lv_label_set_text(label_status, "RUNNING");
        lv_obj_set_style_text_color(label_status, lv_palette_main(LV_PALETTE_GREEN), 0);
    } else {
        lv_label_set_text(label_status, "STOPPED");
        lv_obj_set_style_text_color(label_status, lv_palette_main(LV_PALETTE_RED), 0);
    }
    
    /* Update chart */
    lv_chart_set_next_value(chart_temp, series_inlet, (int32_t)sensors_get_inlet_temp());
    lv_chart_set_next_value(chart_temp, series_outlet, (int32_t)sensors_get_outlet_temp());
    lv_chart_set_next_value(chart_temp, series_setpoint, (int32_t)pid_get_setpoint());
    
    lvgl_unlock();
}
