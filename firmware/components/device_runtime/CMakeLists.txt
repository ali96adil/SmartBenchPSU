idf_component_register(
    SRCS "authorization_policy.cpp" "device_runtime.cpp" "hardware_services.cpp" "provisioning_policy.cpp" "runtime_history.cpp"
    INCLUDE_DIRS "include"
    REQUIRES device_config safety_core
)
