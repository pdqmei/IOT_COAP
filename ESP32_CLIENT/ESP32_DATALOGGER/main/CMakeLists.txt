idf_component_register(
    SRCS "main.c"
    INCLUDE_DIRS "."           # Đổi từ "include" thành "."
    REQUIRES 
        datalogger
        nvs_flash
)