idf_component_register(
    SRCS "app_main.cpp" "diagnostics.cpp"
    EMBED_TXTFILES "dashboard/diagnostics.html" "dashboard/diagnostics.css" "dashboard/diagnostics.js"
    INCLUDE_DIRS "."
    REQUIRES esp_system esp_timer freertos device_config device_runtime safety_core dps5005_protocol
)
