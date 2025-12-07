#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "nvs_flash.h"
#include "esp_http_server.h"
#include "driver/gpio.h"
#include "esp_rom_sys.h"

#define PIN_ENABLE 47
#define PIN_STEP   21
#define PIN_DIR    17

extern const uint8_t index_html_start[] asm("_binary_index_html_start");
extern const uint8_t index_html_end[]   asm("_binary_index_html_end");

extern const uint8_t style_css_start[] asm("_binary_style_css_start");
extern const uint8_t style_css_end[]   asm("_binary_style_css_end");

extern const uint8_t script_js_start[] asm("_binary_script_js_start");
extern const uint8_t script_js_end[]   asm("_binary_script_js_end");

static const char *TAG = "A4988_WEB";

static volatile int32_t step_counter = 0;
static SemaphoreHandle_t step_mutex;

void step_motor(int steps, int us_delay) {
    if (steps == 0) return;

    gpio_set_level(PIN_ENABLE, 0); // enable

    bool direction = (steps > 0);
    gpio_set_level(PIN_DIR, direction);

    int total = abs(steps);

    for (int i = 0; i < total; i++) {
        gpio_set_level(PIN_STEP, 1);
        esp_rom_delay_us(us_delay);
        gpio_set_level(PIN_STEP, 0);
        esp_rom_delay_us(us_delay);

        xSemaphoreTake(step_mutex, portMAX_DELAY);
        step_counter += (direction ? 1 : -1);
        xSemaphoreGive(step_mutex);
    }

    gpio_set_level(PIN_ENABLE, 1);
}

// ------------------- SERVIR ARCHIVOS -------------------
static esp_err_t index_handler(httpd_req_t *req) {
    httpd_resp_set_type(req, "text/html");
    httpd_resp_send(req, (const char *)index_html_start, index_html_end - index_html_start);
    return ESP_OK;
}

static esp_err_t css_handler(httpd_req_t *req) {
    httpd_resp_set_type(req, "text/css");
    httpd_resp_send(req, (const char *)style_css_start, style_css_end - style_css_start);
    return ESP_OK;
}

static esp_err_t js_handler(httpd_req_t *req) {
    httpd_resp_set_type(req, "application/javascript");
    httpd_resp_send(req, (const char *)script_js_start, script_js_end - script_js_start);
    return ESP_OK;
}

// ------------------- APIS -------------------
static esp_err_t api_move(httpd_req_t *req) {
    char buf[32];
    char query[64];

    if (httpd_req_get_url_query_str(req, query, sizeof(query)) == ESP_OK) {
        if (httpd_query_key_value(query, "steps", buf, sizeof(buf)) == ESP_OK) {
            int s = atoi(buf);
            step_motor(s, 1500);   // velocidad constante
        }
    }

    httpd_resp_send(req, "OK", 2);
    return ESP_OK;
}

static esp_err_t api_calibrate(httpd_req_t *req) {
    xSemaphoreTake(step_mutex, portMAX_DELAY);
    step_counter = 0;
    xSemaphoreGive(step_mutex);
    httpd_resp_send(req, "RESET", 5);
    return ESP_OK;
}

static esp_err_t api_count(httpd_req_t *req) {
    char out[32];
    int c;

    xSemaphoreTake(step_mutex, portMAX_DELAY);
    c = step_counter;
    xSemaphoreGive(step_mutex);

    snprintf(out, sizeof(out), "%d", c);
    httpd_resp_send(req, out, strlen(out));
    return ESP_OK;
}

// ------------------- WEB SERVER -------------------
httpd_handle_t start_webserver(void) {
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();

    httpd_handle_t server = NULL;

    if (httpd_start(&server, &config) == ESP_OK) {

        httpd_uri_t root = {"/", HTTP_GET, index_handler};
        httpd_uri_t css  = {"/style.css", HTTP_GET, css_handler};
        httpd_uri_t js   = {"/script.js", HTTP_GET, js_handler};

        httpd_uri_t move = {"/api/move", HTTP_GET, api_move};
        httpd_uri_t cal  = {"/api/calibrate", HTTP_GET, api_calibrate};
        httpd_uri_t cnt  = {"/api/count", HTTP_GET, api_count};

        httpd_register_uri_handler(server, &root);
        httpd_register_uri_handler(server, &css);
        httpd_register_uri_handler(server, &js);
        httpd_register_uri_handler(server, &move);
        httpd_register_uri_handler(server, &cal);
        httpd_register_uri_handler(server, &cnt);
    }

    return server;
}

// ------------------- WIFI STA -------------------
void wifi_init_sta(void) {
    esp_netif_init();
    esp_event_loop_create_default();
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    esp_wifi_init(&cfg);

    wifi_config_t conf = {
        .sta = {
            .ssid = "TIGO",
            .password = "OlivaFamilia",
        }
    };

    esp_wifi_set_mode(WIFI_MODE_STA);
    esp_wifi_set_config(WIFI_IF_STA, &conf);
    esp_wifi_start();
    esp_wifi_connect();
}

// ------------------- MAIN -------------------
void app_main(void) {
    nvs_flash_init();

    step_mutex = xSemaphoreCreateMutex();

    gpio_set_direction(PIN_ENABLE, GPIO_MODE_OUTPUT);
    gpio_set_direction(PIN_STEP, GPIO_MODE_OUTPUT);
    gpio_set_direction(PIN_DIR,   GPIO_MODE_OUTPUT);
    gpio_set_level(PIN_ENABLE, 1);

    wifi_init_sta();
    start_webserver();

    ESP_LOGI(TAG, "Servidor listo");
}
