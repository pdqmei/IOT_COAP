/**
 * @file coap_client.h
 * @brief CoAP Client
 */

#ifndef COAP_CLIENT_H
#define COAP_CLIENT_H

#include "esp_err.h"
#include <stdbool.h>

void coap_init(void);
esp_err_t coap_send_data(float temp, float hum);
esp_err_t coap_send_data_with_relay(float temp, float hum, bool relay_state);

#endif