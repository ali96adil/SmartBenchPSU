idf_component_register(
    SRCS "config_codec.cpp" "hardware_profile.cpp" "nvs_config_store.cpp"
    INCLUDE_DIRS "include"
    REQUIRES nvs_flash safety_core
)
