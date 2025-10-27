/**
 * @file sht31.h
 * @brief SHT31 Sensor Driver
 */

#ifndef SHT31_H
#define SHT31_H

#include "esp_err.h"

#define SHT31_ADDR  0x44

esp_err_t sht31_read(float *temp, float *hum);

#endif