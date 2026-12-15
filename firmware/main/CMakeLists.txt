idf_component_register(
    SRCS "ota_boot.cpp" "ota_partition.cpp" "app_main.cpp" "diagnostics.cpp" "home.cpp"
    EMBED_TXTFILES "dashboard/diagnostics.html" "dashboard/diagnostics.css" "dashboard/diagnostics.js"
    INCLUDE_DIRS "."
    REQUIRES mqtt protocomm app_update esp_http_server esp_netif esp_wifi esp_event nvs_flash esp_system esp_timer freertos device_config device_runtime safety_core dps5005_protocol
)

if(CONFIG_BT_NIMBLE_ENABLED AND CONFIG_ESP_PROTOCOMM_SUPPORT_SECURITY_VERSION_2)
    target_sources(${COMPONENT_LIB} PRIVATE "ble_setup.cpp" "station_trial.cpp")
endif()

if(CONFIG_SB_DIRECT_MQTT)
    target_sources(${COMPONENT_LIB} PRIVATE "direct_mqtt.cpp" "mqtt_settings.cpp")
    target_link_libraries(${COMPONENT_LIB} PRIVATE idf::json idf::mbedtls)
endif()

if(CONFIG_SB_MQTT_SIMULATION)
    target_sources(${COMPONENT_LIB} PRIVATE "mqtt_simulation.cpp")
endif()
