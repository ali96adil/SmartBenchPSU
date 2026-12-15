#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
touch "$tmp"/{esp_netif,esp_wifi}.h
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -I"$tmp" -Ifirmware/main \
    -Ifirmware/components/device_runtime/include \
    firmware/components/device_runtime/{network_owner,provisioning_policy,wifi_setup}.cpp \
    tests/cpp/test_station_trial.cpp -o "$tmp/test"
"$tmp/test"
