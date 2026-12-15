#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
g++ -pthread -std=c++17 -Wall -Wextra -Werror -pedantic \
    -Ifirmware/components/{device_runtime,device_config,safety_core,dps5005_protocol}/include \
    firmware/components/dps5005_protocol/{dps5005_protocol,dps5005_read_client}.cpp \
    firmware/components/device_config/{config_codec,hardware_profile}.cpp \
    firmware/components/safety_core/safety_core.cpp \
    firmware/components/device_runtime/{device_runtime,runtime_history,hardware_services,bench_monitor,authorization_policy,scpi_parser,mqtt_policy}.cpp \
    tests/cpp/test_bench_monitor.cpp -o "$tmp/monitor"
"$tmp/monitor"
