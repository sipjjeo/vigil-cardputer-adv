idf_component_register(
    SRCS "main.c" "ui.c" "api.c" "util.c" "net.c" "input.c" "cfg.c" "wifi.c"
         "font_cjk11.c" "font_cjk12.c" "font_cjk14.c" "font_cjk16.c"
    INCLUDE_DIRS "."
    REQUIRES lvgl esp_wifi esp_netif esp_event esp_lcd esp_http_client esp-tls nvs_flash driver esp_timer esp_system freertos heap
    PRIV_REQUIRES mbedtls
)
target_compile_options(${COMPONENT_LIB} PRIVATE -Wno-unused-function -Wno-unused-variable -Wno-format)
