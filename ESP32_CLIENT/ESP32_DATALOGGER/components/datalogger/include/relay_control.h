/**
 * @file relay_control.h
 * @brief Relay Control Module for Fan Control
 * 
 * Điều khiển relay 5V để bật/tắt quạt dựa trên nhiệt độ
 */

#ifndef RELAY_CONTROL_H
#define RELAY_CONTROL_H

#include "esp_err.h"
#include <stdbool.h>

// Cấu hình relay
#define RELAY_GPIO          GPIO_NUM_23    // GPIO23 điều khiển relay
#define TEMP_THRESHOLD      32.0f          // Ngưỡng nhiệt độ (°C)
#define RELAY_ON_LEVEL      1              // Logic HIGH để bật relay
#define RELAY_OFF_LEVEL     0              // Logic LOW để tắt relay

/**
 * @brief Khởi tạo module relay
 * @return ESP_OK nếu thành công
 */
esp_err_t relay_init(void);

/**
 * @brief Bật relay (bật quạt)
 */
void relay_on(void);

/**
 * @brief Tắt relay (tắt quạt)
 */
void relay_off(void);

/**
 * @brief Kiểm tra trạng thái relay
 * @return true nếu relay đang bật, false nếu đang tắt
 */
bool relay_get_state(void);

/**
 * @brief Điều khiển relay tự động dựa trên nhiệt độ
 * @param temperature Nhiệt độ hiện tại (°C)
 * @return true nếu relay được bật, false nếu tắt
 */
bool relay_auto_control(float temperature);

#endif // RELAY_CONTROL_H