idf_component_register(
    SRCS "app_main.cpp"
    INCLUDE_DIRS "."
    REQUIRES esp_system esp_timer freertos device_config device_runtime safety_core dps5005_protocol
)
