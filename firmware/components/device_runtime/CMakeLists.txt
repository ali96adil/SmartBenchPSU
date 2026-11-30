idf_component_register(
    SRCS "device_runtime.cpp" "runtime_history.cpp"
    INCLUDE_DIRS "include"
    REQUIRES device_config safety_core
)
