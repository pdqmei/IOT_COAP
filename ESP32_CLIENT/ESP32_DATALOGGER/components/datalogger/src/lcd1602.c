/**
 * @file lcd1602.c
 * @brief LCD1602 with PCF8574 - Fixed for proper display
 */

#include "lcd1602.h"
#include "i2c_config.h"
#include "esp_log.h"
#include "esp_rom_sys.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <stdio.h>
#include <string.h>

static const char *TAG = "LCD";

#define LCD_BACKLIGHT 0x08
#define En 0x04
#define Rs 0x01

static uint8_t lcd_address = 0x27;

// Forward declarations
static void lcd_set_cursor(uint8_t row, uint8_t col);
static void lcd_print(const char *str);

// I2C Scanner
static bool i2c_scan_address(uint8_t addr)
{
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (addr << 1) | I2C_MASTER_WRITE, true);
    i2c_master_stop(cmd);
    esp_err_t ret = i2c_master_cmd_begin(I2C_MASTER_NUM, cmd, pdMS_TO_TICKS(50));
    i2c_cmd_link_delete(cmd);
    return (ret == ESP_OK);
}

static void lcd_write_nibble(uint8_t data)
{
    uint8_t buf = data | LCD_BACKLIGHT;
    i2c_cmd_handle_t cmd = i2c_cmd_link_create();
    i2c_master_start(cmd);
    i2c_master_write_byte(cmd, (lcd_address << 1) | I2C_MASTER_WRITE, true);
    
    // Pulse EN: Low -> High -> Low
    i2c_master_write_byte(cmd, buf, true);           // EN low
    i2c_master_write_byte(cmd, buf | En, true);      // EN high
    i2c_master_write_byte(cmd, buf, true);           // EN low
    
    i2c_master_stop(cmd);
    i2c_master_cmd_begin(I2C_MASTER_NUM, cmd, pdMS_TO_TICKS(1000));
    i2c_cmd_link_delete(cmd);
    
    esp_rom_delay_us(50); // Use microsecond delay for better timing
}

static void lcd_send_byte(uint8_t data, uint8_t mode)
{
    uint8_t high = (data & 0xF0) | mode;
    uint8_t low = ((data << 4) & 0xF0) | mode;
    lcd_write_nibble(high);
    lcd_write_nibble(low);
}

static void lcd_cmd(uint8_t cmd)
{
    lcd_send_byte(cmd, 0);
    if (cmd <= 0x03) {
        vTaskDelay(pdMS_TO_TICKS(5)); // Clear/Home need longer delay
    } else {
        esp_rom_delay_us(100);
    }
}

static void lcd_data(uint8_t data)
{
    lcd_send_byte(data, Rs);
    esp_rom_delay_us(50);
}

static void lcd_set_cursor(uint8_t row, uint8_t col)
{
    uint8_t pos = (row == 0) ? (0x80 + col) : (0xC0 + col);
    lcd_cmd(pos);
}

static void lcd_print(const char *str)
{
    while (*str) {
        lcd_data(*str++);
    }
}

void lcd_init(void)
{
    ESP_LOGI(TAG, "Scanning I2C bus...");
    
    // Scan common addresses
    uint8_t addresses[] = {0x27, 0x3F, 0x20, 0x38};
    bool found = false;
    
    for (int i = 0; i < 4; i++) {
        if (i2c_scan_address(addresses[i])) {
            lcd_address = addresses[i];
            found = true;
            ESP_LOGI(TAG, "LCD found at 0x%02X", lcd_address);
            break;
        }
    }
    
    if (!found) {
        ESP_LOGE(TAG, "LCD not found! Check wiring!");
        return;
    }
    
    // Wait for LCD power-up (minimum 40ms after VCC rises to 4.5V)
    ESP_LOGI(TAG, "Initializing LCD...");
    vTaskDelay(pdMS_TO_TICKS(50));
    
    // Initialization sequence according to HD44780 datasheet
    // Step 1: Function set (8-bit mode) - 3 times
    lcd_write_nibble(0x30);
    vTaskDelay(pdMS_TO_TICKS(5));
    
    lcd_write_nibble(0x30);
    esp_rom_delay_us(150);
    
    lcd_write_nibble(0x30);
    esp_rom_delay_us(150);
    
    // Step 2: Switch to 4-bit mode
    lcd_write_nibble(0x20);
    esp_rom_delay_us(150);
    
    // Step 3: Function set: 4-bit, 2 lines, 5x8 dots
    lcd_cmd(0x28);
    
    // Step 4: Display OFF
    lcd_cmd(0x08);
    
    // Step 5: Clear display
    lcd_cmd(0x01);
    vTaskDelay(pdMS_TO_TICKS(2));
    
    // Step 6: Entry mode set: increment cursor, no display shift
    lcd_cmd(0x06);
    
    // Step 7: Display ON, cursor OFF, blink OFF
    lcd_cmd(0x0C);
    
    ESP_LOGI(TAG, "LCD initialized successfully!");
    
    // Test message
    lcd_clear();
    lcd_set_cursor(0, 0);
    lcd_print("LCD Ready!");
    lcd_set_cursor(1, 0);
    lcd_print("ESP32 Online");
    vTaskDelay(pdMS_TO_TICKS(2000));
}

void lcd_clear(void)
{
    lcd_cmd(0x01);
    vTaskDelay(pdMS_TO_TICKS(2));
}

void lcd_display(float temp, float hum)
{
    char line1[17], line2[17];
    
    // Format without special characters (use simple C or %)
    snprintf(line1, sizeof(line1), "Temp: %.1fC", temp);
    snprintf(line2, sizeof(line2), "Hum:  %.1f%%", hum);
    
    lcd_clear();
    
    lcd_set_cursor(0, 0);
    lcd_print(line1);
    
    lcd_set_cursor(1, 0);
    lcd_print(line2);
    
    ESP_LOGI(TAG, "   Display: %.1fC | %.1f%%", temp, hum);
}