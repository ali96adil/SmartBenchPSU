idf_component_register(
    SRCS "ota_boot.cpp" "app_main.cpp" "diagnostics.cpp" "home.cpp"
    EMBED_TXTFILES "dashboard/diagnostics.html" "dashboard/diagnostics.css" "dashboard/diagnostics.js"
    INCLUDE_DIRS "."
    REQUIRES app_update esp_http_server esp_netif esp_wifi esp_event nvs_flash esp_system esp_timer freertos device_config device_runtime safety_core dps5005_protocol
)
