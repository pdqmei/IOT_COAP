/**
 * @file relay_control.c
 * @brief Relay Control Implementation
 */

#include "relay_control.h"
#include "driver/gpio.h"
#include "esp_log.h"

static const char *TAG = "RELAY";
static bool relay_state = false;

esp_err_t relay_init(void)
{
    ESP_LOGI(TAG, "Initializing relay on GPIO%d", RELAY_GPIO);
    
    // Cấu hình GPIO cho relay
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << RELAY_GPIO),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    
    esp_err_t ret = gpio_config(&io_conf);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to configure GPIO: %s", esp_err_to_name(ret));
        return ret;
    }
    
    // Tắt relay ban đầu
    relay_off();
    
    ESP_LOGI(TAG, "Relay initialized successfully");
    ESP_LOGI(TAG, "Temperature threshold: %.1f°C", TEMP_THRESHOLD);
    
    return ESP_OK;
}

void relay_on(void)
{
    gpio_set_level(RELAY_GPIO, RELAY_ON_LEVEL);
    relay_state = true;
    ESP_LOGI(TAG, "Relay ON - Fan RUNNING");
}

void relay_off(void)
{
    gpio_set_level(RELAY_GPIO, RELAY_OFF_LEVEL);
    relay_state = false;
    ESP_LOGI(TAG, "Relay OFF - Fan STOPPED");
}

bool relay_get_state(void)
{
    return relay_state;
}

bool relay_auto_control(float temperature)
{
    bool previous_state = relay_state;
    
    if (temperature >= TEMP_THRESHOLD) {
        if (!relay_state) {
            relay_on();
            ESP_LOGW(TAG, "HIGH TEMP: %.1f°C >= %.1f°C - Turning ON fan", 
                     temperature, TEMP_THRESHOLD);
        }
    } else {
        if (relay_state) {
            relay_off();
            ESP_LOGI(TAG, "NORMAL TEMP: %.1f°C < %.1f°C - Turning OFF fan", 
                     temperature, TEMP_THRESHOLD);
        }
    }
    
    // Log nếu không có thay đổi
    if (relay_state == previous_state && relay_state) {
        ESP_LOGD(TAG, "Fan still running (temp: %.1f°C)", temperature);
    }
    
    return relay_state;
}