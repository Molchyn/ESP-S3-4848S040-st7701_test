/**
 * Web Server Implementation with REST API and WebSocket
 */

#include "web_server.h"
#include "sensor_driver.h"
#include "motor_driver.h"
#include "pid_controller.h"
#include "nvs_storage.h"
#include "esp_log.h"
#include "esp_http_server.h"
#include "cJSON.h"
#include <string.h>

static const char *TAG = "web";
static httpd_handle_t server = NULL;

/* HTML Page */
static const char html_page[] = "<!DOCTYPE html>\n"
"<html>\n"
"<head>\n"
"<meta name='viewport' content='width=device-width, initial-scale=1'>\n"
"<title>Chamber Controller</title>\n"
"<style>\n"
"body{font-family:Arial;margin:20px;background:#f0f0f0}\n"
".container{max-width:800px;margin:auto;background:white;padding:20px;border-radius:10px;box-shadow:0 2px 10px rgba(0,0,0,0.1)}\n"
"h1{color:#333;text-align:center}\n"
".status{display:flex;justify-content:space-around;margin:20px 0}\n"
".card{background:#f9f9f9;padding:15px;border-radius:8px;text-align:center;flex:1;margin:5px}\n"
".value{font-size:24px;font-weight:bold;color:#007bff}\n"
".label{color:#666;margin-top:5px}\n"
".controls{margin:20px 0}\n"
".slider-container{margin:15px 0}\n"
".slider-container label{display:block;margin-bottom:5px}\n"
"input[type=range]{width:100%;height:6px}\n"
".buttons{display:flex;justify-content:space-around;margin:20px 0}\n"
"button{padding:12px 24px;font-size:16px;border:none;border-radius:5px;cursor:pointer;flex:1;margin:5px}\n"
".start{background:#28a745;color:white}\n"
".stop{background:#dc3545;color:white}\n"
".save{background:#007bff;color:white}\n"
"button:hover{opacity:0.8}\n"
"#chart{width:100%;height:300px;background:#f9f9f9;border-radius:8px;margin:20px 0}\n"
"</style>\n"
"</head>\n"
"<body>\n"
"<div class='container'>\n"
"<h1>Chamber Controller</h1>\n"
"<div class='status'>\n"
"<div class='card'><div class='value' id='inlet'>--</div><div class='label'>Inlet Temp (°C)</div></div>\n"
"<div class='card'><div class='value' id='outlet'>--</div><div class='label'>Outlet Temp (°C)</div></div>\n"
"<div class='card'><div class='value' id='avg'>--</div><div class='label'>Average (°C)</div></div>\n"
"</div>\n"
"<div class='card'>\n"
"<div class='value' id='status'>STOPPED</div>\n"
"<div class='label'>Status</div>\n"
"</div>\n"
"<canvas id='chart'></canvas>\n"
"<div class='controls'>\n"
"<div class='slider-container'>\n"
"<label>Setpoint: <span id='sp-val'>25.0</span> °C</label>\n"
"<input type='range' id='setpoint' min='10' max='40' step='0.1' value='25' oninput='updateSetpoint(this.value)'>\n"
"</div>\n"
"<div class='slider-container'>\n"
"<label>Kp: <span id='kp-val'>100</span></label>\n"
"<input type='range' id='kp' min='0' max='500' value='100' oninput='updateKp(this.value)'>\n"
"</div>\n"
"<div class='slider-container'>\n"
"<label>Ki: <span id='ki-val'>5.0</span></label>\n"
"<input type='range' id='ki' min='0' max='20' step='0.1' value='5' oninput='updateKi(this.value)'>\n"
"</div>\n"
"<div class='slider-container'>\n"
"<label>Kd: <span id='kd-val'>20</span></label>\n"
"<input type='range' id='kd' min='0' max='100' value='20' oninput='updateKd(this.value)'>\n"
"</div>\n"
"</div>\n"
"<div class='buttons'>\n"
"<button class='start' onclick='sendCommand(\"start\")'>START</button>\n"
"<button class='stop' onclick='sendCommand(\"stop\")'>STOP</button>\n"
"<button class='save' onclick='sendCommand(\"save\")'>SAVE</button>\n"
"</div>\n"
"</div>\n"
"<script>\n"
"let chartData={inlet:[],outlet:[],setpoint:[]};\n"
"function updateStatus(){\n"
"fetch('/api/status').then(r=>r.json()).then(d=>{\n"
"document.getElementById('inlet').textContent=d.inlet.toFixed(1);\n"
"document.getElementById('outlet').textContent=d.outlet.toFixed(1);\n"
"document.getElementById('avg').textContent=d.avg.toFixed(1);\n"
"document.getElementById('status').textContent=d.running?'RUNNING':'STOPPED';\n"
"chartData.inlet.push(d.inlet);\n"
"chartData.outlet.push(d.outlet);\n"
"chartData.setpoint.push(d.setpoint);\n"
"if(chartData.inlet.length>60){chartData.inlet.shift();chartData.outlet.shift();chartData.setpoint.shift();}\n"
"drawChart();\n"
"});\n"
"}\n"
"function sendCommand(cmd){\n"
"fetch('/api/'+cmd,{method:'POST'});\n"
"}\n"
"function updateSetpoint(v){document.getElementById('sp-val').textContent=v;fetch('/api/setpoint?v='+v,{method:'POST'});}\n"
"function updateKp(v){document.getElementById('kp-val').textContent=v;fetch('/api/kp?v='+v,{method:'POST'});}\n"
"function updateKi(v){document.getElementById('ki-val').textContent=v;fetch('/api/ki?v='+v,{method:'POST'});}\n"
"function updateKd(v){document.getElementById('kd-val').textContent=v;fetch('/api/kd?v='+v,{method:'POST'});}\n"
"function drawChart(){\n"
"let c=document.getElementById('chart');\n"
"let ctx=c.getContext('2d');\n"
"c.width=c.offsetWidth;c.height=300;\n"
"ctx.clearRect(0,0,c.width,c.height);\n"
"let max=50,min=0;\n"
"function drawLine(data,color){\n"
"ctx.strokeStyle=color;ctx.lineWidth=2;ctx.beginPath();\n"
"data.forEach((v,i)=>{\n"
"let x=i*c.width/60;let y=c.height-(v-min)/(max-min)*c.height;\n"
"i===0?ctx.moveTo(x,y):ctx.lineTo(x,y);\n"
"});ctx.stroke();\n"
"}\n"
"drawLine(chartData.inlet,'#ff0000');\n"
"drawLine(chartData.outlet,'#0000ff');\n"
"drawLine(chartData.setpoint,'#00ff00');\n"
"}\n"
"setInterval(updateStatus,1000);\n"
"updateStatus();\n"
"</script>\n"
"</body>\n"
"</html>";

/* HTTP Handlers */
static esp_err_t root_handler(httpd_req_t *req)
{
    httpd_resp_set_type(req, "text/html");
    httpd_resp_send(req, html_page, strlen(html_page));
    return ESP_OK;
}

static esp_err_t status_handler(httpd_req_t *req)
{
    cJSON *root = cJSON_CreateObject();
    cJSON_AddNumberToObject(root, "inlet", sensors_get_inlet_temp());
    cJSON_AddNumberToObject(root, "outlet", sensors_get_outlet_temp());
    cJSON_AddNumberToObject(root, "avg", sensors_get_avg_temp());
    cJSON_AddNumberToObject(root, "setpoint", pid_get_setpoint());
    cJSON_AddNumberToObject(root, "motor", motor_get_power());
    cJSON_AddBoolToObject(root, "running", pid_is_enabled());
    
    float kp, ki, kd;
    pid_get_tuning(&kp, &ki, &kd);
    cJSON_AddNumberToObject(root, "kp", kp);
    cJSON_AddNumberToObject(root, "ki", ki);
    cJSON_AddNumberToObject(root, "kd", kd);
    
    char *json_str = cJSON_Print(root);
    httpd_resp_set_type(req, "application/json");
    httpd_resp_send(req, json_str, strlen(json_str));
    
    free(json_str);
    cJSON_Delete(root);
    return ESP_OK;
}

static esp_err_t start_handler(httpd_req_t *req)
{
    pid_set_enabled(true);
    httpd_resp_send(req, "OK", 2);
    return ESP_OK;
}

static esp_err_t stop_handler(httpd_req_t *req)
{
    pid_set_enabled(false);
    motor_stop();
    httpd_resp_send(req, "OK", 2);
    return ESP_OK;
}

static esp_err_t save_handler(httpd_req_t *req)
{
    nvs_save_config();
    httpd_resp_send(req, "OK", 2);
    return ESP_OK;
}

static esp_err_t setpoint_handler(httpd_req_t *req)
{
    char query[64];
    if (httpd_req_get_url_query_str(req, query, sizeof(query)) == ESP_OK) {
        char value_str[32];
        if (httpd_query_key_value(query, "v", value_str, sizeof(value_str)) == ESP_OK) {
            float setpoint = atof(value_str);
            pid_set_setpoint(setpoint);
            nvs_set_setpoint(setpoint);
        }
    }
    httpd_resp_send(req, "OK", 2);
    return ESP_OK;
}

static esp_err_t kp_handler(httpd_req_t *req)
{
    char query[64];
    if (httpd_req_get_url_query_str(req, query, sizeof(query)) == ESP_OK) {
        char value_str[32];
        if (httpd_query_key_value(query, "v", value_str, sizeof(value_str)) == ESP_OK) {
            float kp, ki, kd;
            pid_get_tuning(&kp, &ki, &kd);
            kp = atof(value_str);
            pid_set_tuning(kp, ki, kd);
            nvs_set_pid_params(kp, ki, kd);
        }
    }
    httpd_resp_send(req, "OK", 2);
    return ESP_OK;
}

static esp_err_t ki_handler(httpd_req_t *req)
{
    char query[64];
    if (httpd_req_get_url_query_str(req, query, sizeof(query)) == ESP_OK) {
        char value_str[32];
        if (httpd_query_key_value(query, "v", value_str, sizeof(value_str)) == ESP_OK) {
            float kp, ki, kd;
            pid_get_tuning(&kp, &ki, &kd);
            ki = atof(value_str);
            pid_set_tuning(kp, ki, kd);
            nvs_set_pid_params(kp, ki, kd);
        }
    }
    httpd_resp_send(req, "OK", 2);
    return ESP_OK;
}

static esp_err_t kd_handler(httpd_req_t *req)
{
    char query[64];
    if (httpd_req_get_url_query_str(req, query, sizeof(query)) == ESP_OK) {
        char value_str[32];
        if (httpd_query_key_value(query, "v", value_str, sizeof(value_str)) == ESP_OK) {
            float kp, ki, kd;
            pid_get_tuning(&kp, &ki, &kd);
            kd = atof(value_str);
            pid_set_tuning(kp, ki, kd);
            nvs_set_pid_params(kp, ki, kd);
        }
    }
    httpd_resp_send(req, "OK", 2);
    return ESP_OK;
}

esp_err_t web_server_init(void)
{
    ESP_LOGI(TAG, "Initializing web server");
    return ESP_OK;
}

esp_err_t web_server_start(void)
{
    if (server != NULL) {
        ESP_LOGW(TAG, "Server already running");
        return ESP_OK;
    }
    
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.server_port = 80;
    config.max_uri_handlers = 16;
    
    ESP_LOGI(TAG, "Starting HTTP server on port %d", config.server_port);
    
    if (httpd_start(&server, &config) != ESP_OK) {
        ESP_LOGE(TAG, "Failed to start HTTP server");
        return ESP_FAIL;
    }
    
    /* Register URI handlers */
    httpd_uri_t uri_root = {
        .uri = "/",
        .method = HTTP_GET,
        .handler = root_handler,
    };
    httpd_register_uri_handler(server, &uri_root);
    
    httpd_uri_t uri_status = {
        .uri = "/api/status",
        .method = HTTP_GET,
        .handler = status_handler,
    };
    httpd_register_uri_handler(server, &uri_status);
    
    httpd_uri_t uri_start = {
        .uri = "/api/start",
        .method = HTTP_POST,
        .handler = start_handler,
    };
    httpd_register_uri_handler(server, &uri_start);
    
    httpd_uri_t uri_stop = {
        .uri = "/api/stop",
        .method = HTTP_POST,
        .handler = stop_handler,
    };
    httpd_register_uri_handler(server, &uri_stop);
    
    httpd_uri_t uri_save = {
        .uri = "/api/save",
        .method = HTTP_POST,
        .handler = save_handler,
    };
    httpd_register_uri_handler(server, &uri_save);
    
    httpd_uri_t uri_setpoint = {
        .uri = "/api/setpoint",
        .method = HTTP_POST,
        .handler = setpoint_handler,
    };
    httpd_register_uri_handler(server, &uri_setpoint);
    
    httpd_uri_t uri_kp = {
        .uri = "/api/kp",
        .method = HTTP_POST,
        .handler = kp_handler,
    };
    httpd_register_uri_handler(server, &uri_kp);
    
    httpd_uri_t uri_ki = {
        .uri = "/api/ki",
        .method = HTTP_POST,
        .handler = ki_handler,
    };
    httpd_register_uri_handler(server, &uri_ki);
    
    httpd_uri_t uri_kd = {
        .uri = "/api/kd",
        .method = HTTP_POST,
        .handler = kd_handler,
    };
    httpd_register_uri_handler(server, &uri_kd);
    
    ESP_LOGI(TAG, "Web server started successfully");
    return ESP_OK;
}

void web_server_stop(void)
{
    if (server) {
        httpd_stop(server);
        server = NULL;
        ESP_LOGI(TAG, "Web server stopped");
    }
}
