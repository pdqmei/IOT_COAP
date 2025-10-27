idf_component_register(
    SRCS 
        "src/coap_client.c"
        "src/i2c_config.c"
        "src/lcd1602.c"
        "src/relay_control.c"        # <-- BẮT BUỘC PHẢI CÓ DÒNG NÀY
        "src/sht31.c"
        "src/wifi_manager.c"
    INCLUDE_DIRS 
        "include"
    REQUIRES 
        nvs_flash
        esp_wifi
        esp_event
        driver
        lwip
        espressif__coap
)