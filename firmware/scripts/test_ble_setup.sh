#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cat >"$tmp/protocomm_ble.h" <<'HEADER'
#pragma once
#include <cstdint>
#include <sys/types.h>
using esp_err_t = int;
constexpr int ESP_OK = 0, ESP_FAIL = -1;
struct protocomm_t {};
struct protocomm_ble_name_uuid_t { const char* name; std::uint16_t uuid; };
struct protocomm_ble_config_t {
  char device_name[30]; std::uint8_t service_uuid[16];
  protocomm_ble_name_uuid_t* nu_lookup; ssize_t nu_lookup_count;
};
using Handler = int(*)(std::uint32_t,const std::uint8_t*,ssize_t,std::uint8_t**,ssize_t*,void*);
protocomm_t* protocomm_new();
void protocomm_delete(protocomm_t*);
int protocomm_get_sec_version(protocomm_t*,int*,std::uint8_t*);
int protocomm_set_version(protocomm_t*,const char*,const char*);
int protocomm_set_security(protocomm_t*,const char*,const int*,const void*);
int protocomm_add_endpoint(protocomm_t*,const char*,Handler,void*);
int protocomm_ble_start(protocomm_t*,const protocomm_ble_config_t*);
int protocomm_ble_stop(protocomm_t*);
HEADER
cat >"$tmp/protocomm_security2.h" <<'HEADER'
#pragma once
inline constexpr int protocomm_security2 = 2;
struct protocomm_security2_params_t {
  const char* salt; std::uint16_t salt_len;
  const char* verifier; std::uint16_t verifier_len;
};
HEADER
echo 'std::int64_t esp_timer_get_time();' > "$tmp/esp_timer.h"
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -I"$tmp" -Ifirmware/main \
    -Ifirmware/components/device_runtime/include \
    firmware/components/device_runtime/{network_owner,provisioning_policy,wifi_setup}.cpp \
    firmware/main/ble_setup.cpp tests/cpp/test_ble_setup.cpp -o "$tmp/test"
"$tmp/test" "$@"
