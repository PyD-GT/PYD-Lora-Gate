#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_rom_sys.h"

#define PIN_ENABLE   47
#define PIN_STEP     21
#define PIN_DIR      17

static const char *TAG = "A4988";

void stepper_task(void *arg)
{
    // Dir (1 = CW, 0 = CCW)
    int direction = 1;
    gpio_set_level(PIN_DIR, direction);

    ESP_LOGI(TAG, "Motor iniciado en dirección: %s",
             direction ? "CW" : "CCW");

    while (1) {

        // STEP
        gpio_set_level(PIN_STEP, 1);
        esp_rom_delay_us(5);       
        gpio_set_level(PIN_STEP, 0);
        esp_rom_delay_us(1500);  // Cada 1.5ms

        // delay del core
        vTaskDelay(0); 
    }
}

void app_main(void)
{
    // Configurar GPIOs
    gpio_config_t io_conf = {
        .mode = GPIO_MODE_OUTPUT,
        .pin_bit_mask = (1ULL << PIN_ENABLE) | (1ULL << PIN_STEP) | (1ULL << PIN_DIR),
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&io_conf);

    // Habilitar driver (activo en LOW)
    gpio_set_level(PIN_ENABLE, 0);

    ESP_LOGI(TAG, "Inicializando motor...");

    // Crear task del motor en core 0
    xTaskCreatePinnedToCore(stepper_task, "stepper", 4096, NULL, 10, NULL, 0);

    // app_main duerme siempre
    while (1) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
