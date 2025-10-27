/**
 * @file sht31.c
 */

#include "sht31.h"
#include "i2c_config.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "SHT31";

esp_err_t sht31_read(float *temp, float *hum)
{
    uint8_t data[6];
    uint8_t cmd[2] = {0x24, 0x00}; // High repeatability measurement
    
    // Send measurement command
    i2c_cmd_handle_t cmd_handle = i2c_cmd_link_create();
    i2c_master_start(cmd_handle);
    i2c_master_write_byte(cmd_handle, (SHT31_ADDR << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write(cmd_handle, cmd, 2, true);
    i2c_master_stop(cmd_handle);
    esp_err_t ret = i2c_master_cmd_begin(I2C_MASTER_NUM, cmd_handle, pdMS_TO_TICKS(1000));
    i2c_cmd_link_delete(cmd_handle);
    
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to send command");
        return ret;
    }
    
    vTaskDelay(pdMS_TO_TICKS(20)); // Wait for measurement
    
    // Read data
    cmd_handle = i2c_cmd_link_create();
    i2c_master_start(cmd_handle);
    i2c_master_write_byte(cmd_handle, (SHT31_ADDR << 1) | I2C_MASTER_READ, true);
    i2c_master_read(cmd_handle, data, 6, I2C_MASTER_LAST_NACK);
    i2c_master_stop(cmd_handle);
    ret = i2c_master_cmd_begin(I2C_MASTER_NUM, cmd_handle, pdMS_TO_TICKS(1000));
    i2c_cmd_link_delete(cmd_handle);
    
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to read data");
        return ret;
    }
    
    // Convert to temperature and humidity
    uint16_t temp_raw = (data[0] << 8) | data[1];
    uint16_t hum_raw = (data[3] << 8) | data[4];
    
    *temp = -45.0f + (175.0f * temp_raw / 65535.0f);
    *hum = 100.0f * hum_raw / 65535.0f;
    
    ESP_LOGI(TAG, "🌡️ %.1f°C  💧 %.1f%%", *temp, *hum);
    
    return ESP_OK;
}