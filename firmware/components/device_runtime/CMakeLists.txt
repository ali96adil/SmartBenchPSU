idf_component_register(
    SRCS "bench_monitor.cpp" "signed_update.cpp" "ota_stage.cpp" "ota_trial.cpp" "wifi_setup.cpp" "local_panel.cpp" "network_owner.cpp" "status_queue.cpp" "api_route_policy.cpp" "scpi_parser.cpp" "authorization_policy.cpp" "device_runtime.cpp" "hardware_services.cpp" "mqtt_policy.cpp" "ota_policy.cpp" "provisioning_policy.cpp" "runtime_history.cpp"
    INCLUDE_DIRS "include"
    REQUIRES dps5005_protocol device_config safety_core mbedtls
)
