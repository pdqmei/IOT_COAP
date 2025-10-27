/**
 * @file main.c
 * @brief ESP32 DataLogger - Main Application
 * 
 * Tương thích 100% với Python aiocoap server
 * Điều khiển relay/quạt tự động + gửi trạng thái lên server
 */

#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "nvs_flash.h"

#include "wifi_manager.h"
#include "i2c_config.h"
#include "sht31.h"
#include "lcd1602.h"
#include "coap_client.h"
#include "relay_control.h"

static const char *TAG = "MAIN";

#define INTERVAL_MS 5000  // 5 giây

void app_main(void)
{
    ESP_LOGI(TAG, "========================================");
    ESP_LOGI(TAG, "  ESP32 DATALOGGER STARTING...");
    ESP_LOGI(TAG, "========================================");
    
    // 1. Init NVS
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);
    
    // 2. Init WiFi
    ESP_LOGI(TAG, "[1/6] WiFi...");
    wifi_init();
    
    // 3. Init I2C
    ESP_LOGI(TAG, "[2/6] I2C...");
    i2c_init();
    
    // 4. Init LCD
    ESP_LOGI(TAG, "[3/6] LCD...");
    lcd_init();
    
    // 5. Init Relay
    ESP_LOGI(TAG, "[4/6] Relay...");
    relay_init();
    
    // 6. Init CoAP
    ESP_LOGI(TAG, "[5/6] CoAP...");
    coap_init();
    
    ESP_LOGI(TAG, "[6/6] Ready!");
    ESP_LOGI(TAG, "========================================\n");
    
    // Show startup message
    lcd_clear();
    vTaskDelay(pdMS_TO_TICKS(500));
    
    // TEST RELAY
    ESP_LOGI(TAG, ">>> Testing relay manually...");

    // Main loop
    uint32_t count = 0;
    while (1) {
        count++;
        ESP_LOGI(TAG, "\n========== Loop #%lu ==========", count);
        
        float temp = 0, hum = 0;
        
        if (sht31_read(&temp, &hum) == ESP_OK) {
            ESP_LOGI(TAG, "Temp: %.1f°C | Hum: %.1f%%", temp, hum);
            
            // Auto control relay based on temperature
            bool fan_running = relay_auto_control(temp);
            
            // Update LCD
            lcd_display(temp, hum);
            
            // Send to CoAP server WITH relay status
            if (wifi_is_connected()) {
                coap_send_data_with_relay(temp, hum, fan_running);
                ESP_LOGI(TAG, "Sent to server | Fan: %s", 
                         fan_running ? "ON" : "OFF");
            } else {
                ESP_LOGW(TAG, "WiFi disconnected");
            }
        } else {
            ESP_LOGE(TAG, "Sensor read failed");
        }
        
        ESP_LOGI(TAG, "Next in %ds", INTERVAL_MS/1000);
        ESP_LOGI(TAG, "==================================\n");
        vTaskDelay(pdMS_TO_TICKS(INTERVAL_MS));
    }
}