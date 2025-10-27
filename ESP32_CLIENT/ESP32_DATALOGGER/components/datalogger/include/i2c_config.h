/**
 * @file i2c_config.h
 * @brief I2C Configuration
 */

#ifndef I2C_CONFIG_H
#define I2C_CONFIG_H

#include "driver/i2c.h"

#define I2C_MASTER_NUM      I2C_NUM_0
#define I2C_SDA_GPIO        21
#define I2C_SCL_GPIO        22
#define I2C_FREQ_HZ         100000

void i2c_init(void);

#endif