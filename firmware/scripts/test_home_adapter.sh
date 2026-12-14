#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
mkdir "$tmp/freertos"
touch "$tmp"/{esp_timer,esp_system,esp_event,esp_http_server,esp_log,esp_netif,esp_wifi,nvs}.h \
      "$tmp"/freertos/{FreeRTOS,task}.h
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -I"$tmp" -Ifirmware/main \
    -Ifirmware/components/{device_runtime,device_config,safety_core}/include \
    tests/cpp/test_home_adapter.cpp -o "$tmp/home"
"$tmp/home"
