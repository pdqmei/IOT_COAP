/**
 * @file lcd1602.h
 * @brief LCD1602 I2C Driver với PCF8574 (địa chỉ cố định 0x3F)
 */

#ifndef LCD1602_H
#define LCD1602_H

void lcd_init(void);
void lcd_clear(void);
void lcd_display(float temp, float hum);

#endif
