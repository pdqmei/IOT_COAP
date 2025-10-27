/**
 * @file coap_client.c
 * @brief CoAP Client - Fixed header order + Relay status support
 */

#include "coap_client.h"
#include "esp_log.h"
#include <string.h>
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

// QUAN TRỌNG: Include lwIP socket headers TRƯỚC coap3/coap.h
#include "lwip/sockets.h"
#include "lwip/netdb.h"
#include "lwip/sys.h"

// Bây giờ mới include CoAP
#include "coap3/coap.h"

static const char *TAG = "COAP";

static coap_response_t response_handler(coap_session_t *session,
                                       const coap_pdu_t *sent,
                                       const coap_pdu_t *received,
                                       const coap_mid_t mid)
{
    const uint8_t *data;
    size_t len;
    coap_pdu_code_t code = coap_pdu_get_code(received);
    
    ESP_LOGI(TAG, "Response: %d.%02d", COAP_RESPONSE_CLASS(code), code & 0x1F);
    
    if (coap_get_data(received, &len, &data)) {
        ESP_LOGI(TAG, "   Server: %.*s", (int)len, (char *)data);
    }
    
    return COAP_RESPONSE_OK;
}

void coap_init(void)
{
    coap_startup();
    ESP_LOGI(TAG, "CoAP initialized");
}

esp_err_t coap_send_data(float temp, float hum)
{
    coap_context_t *ctx = NULL;
    coap_session_t *session = NULL;
    coap_pdu_t *pdu = NULL;
    coap_address_t dst;
    coap_optlist_t *optlist = NULL;
    esp_err_t result = ESP_FAIL;
    
    // Create context
    ctx = coap_new_context(NULL);
    if (!ctx) {
        ESP_LOGE(TAG, "Failed to create context");
        return ESP_FAIL;
    }
    
    coap_register_response_handler(ctx, response_handler);
    
    // Setup server address
    coap_address_init(&dst);
    dst.addr.sin.sin_family = AF_INET;
    dst.addr.sin.sin_port = htons(CONFIG_COAP_SERVER_PORT);
    inet_pton(AF_INET, CONFIG_COAP_SERVER_IP, &dst.addr.sin.sin_addr);
    
    // Create session
    session = coap_new_client_session(ctx, NULL, &dst, COAP_PROTO_UDP);
    if (!session) {
        ESP_LOGE(TAG, "Failed to create session");
        goto cleanup;
    }
    
    // Create PDU
    pdu = coap_new_pdu(COAP_MESSAGE_CON, COAP_REQUEST_CODE_POST, session);
    if (!pdu) {
        ESP_LOGE(TAG, "Failed to create PDU");
        goto cleanup;
    }
    
    // Add URI path "sensor"
    coap_insert_optlist(&optlist,
                       coap_new_optlist(COAP_OPTION_URI_PATH, 6, (uint8_t *)"sensor"));
    
    // Add Content-Format: application/json
    uint8_t cf_buf[4];
    coap_insert_optlist(&optlist,
                       coap_new_optlist(COAP_OPTION_CONTENT_FORMAT,
                                       coap_encode_var_safe(cf_buf, sizeof(cf_buf), 
                                                           COAP_MEDIATYPE_APPLICATION_JSON),
                                       cf_buf));
    
    coap_add_optlist_pdu(pdu, &optlist);
    
    // Add JSON payload
    char payload[128];
    int len = snprintf(payload, sizeof(payload),
                      "{\"temperature\": %.1f, \"humidity\": %.1f}",
                      temp, hum);
    
    coap_add_data(pdu, len, (uint8_t *)payload);
    
    ESP_LOGI(TAG, "POST coap://%s:%d/sensor", 
             CONFIG_COAP_SERVER_IP, CONFIG_COAP_SERVER_PORT);
    ESP_LOGI(TAG, "   %s", payload);
    
    // Send
    if (coap_send(session, pdu) == COAP_INVALID_MID) {
        ESP_LOGE(TAG, "Failed to send");
        goto cleanup;
    }
    
    // Wait for response
    for (int i = 0; i < 50; i++) {
        coap_io_process(ctx, 100);
        vTaskDelay(pdMS_TO_TICKS(100));
    }
    
    result = ESP_OK;
    
cleanup:
    if (optlist) coap_delete_optlist(optlist);
    if (session) coap_session_release(session);
    if (ctx) coap_free_context(ctx);
    
    return result;
}

esp_err_t coap_send_data_with_relay(float temp, float hum, bool relay_state)
{
    coap_context_t *ctx = NULL;
    coap_session_t *session = NULL;
    coap_pdu_t *pdu = NULL;
    coap_address_t dst;
    coap_optlist_t *optlist = NULL;
    esp_err_t result = ESP_FAIL;
    
    // Create context
    ctx = coap_new_context(NULL);
    if (!ctx) {
        ESP_LOGE(TAG, "Failed to create context");
        return ESP_FAIL;
    }
    
    coap_register_response_handler(ctx, response_handler);
    
    // Setup server address
    coap_address_init(&dst);
    dst.addr.sin.sin_family = AF_INET;
    dst.addr.sin.sin_port = htons(CONFIG_COAP_SERVER_PORT);
    inet_pton(AF_INET, CONFIG_COAP_SERVER_IP, &dst.addr.sin.sin_addr);
    
    // Create session
    session = coap_new_client_session(ctx, NULL, &dst, COAP_PROTO_UDP);
    if (!session) {
        ESP_LOGE(TAG, "Failed to create session");
        goto cleanup;
    }
    
    // Create PDU
    pdu = coap_new_pdu(COAP_MESSAGE_CON, COAP_REQUEST_CODE_POST, session);
    if (!pdu) {
        ESP_LOGE(TAG, "Failed to create PDU");
        goto cleanup;
    }
    
    // Add URI path "sensor"
    coap_insert_optlist(&optlist,
                       coap_new_optlist(COAP_OPTION_URI_PATH, 6, (uint8_t *)"sensor"));
    
    // Add Content-Format: application/json
    uint8_t cf_buf[4];
    coap_insert_optlist(&optlist,
                       coap_new_optlist(COAP_OPTION_CONTENT_FORMAT,
                                       coap_encode_var_safe(cf_buf, sizeof(cf_buf), 
                                                           COAP_MEDIATYPE_APPLICATION_JSON),
                                       cf_buf));
    
    coap_add_optlist_pdu(pdu, &optlist);
    
    // Add JSON payload WITH relay status
    char payload[128];
    int len = snprintf(payload, sizeof(payload),
                      "{\"temperature\": %.1f, \"humidity\": %.1f, \"fan\": %s}",
                      temp, hum, relay_state ? "true" : "false");
    
    coap_add_data(pdu, len, (uint8_t *)payload);
    
    ESP_LOGI(TAG, "POST coap://%s:%d/sensor", 
             CONFIG_COAP_SERVER_IP, CONFIG_COAP_SERVER_PORT);
    ESP_LOGI(TAG, "   %s", payload);
    
    // Send
    if (coap_send(session, pdu) == COAP_INVALID_MID) {
        ESP_LOGE(TAG, "Failed to send");
        goto cleanup;
    }
    
    // Wait for response
    for (int i = 0; i < 50; i++) {
        coap_io_process(ctx, 100);
        vTaskDelay(pdMS_TO_TICKS(100));
    }
    
    result = ESP_OK;
    
cleanup:
    if (optlist) coap_delete_optlist(optlist);
    if (session) coap_session_release(session);
    if (ctx) coap_free_context(ctx);
    
    return result;
}