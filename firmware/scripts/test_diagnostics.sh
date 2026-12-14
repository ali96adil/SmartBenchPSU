#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -Ifirmware/main \
    -Ifirmware/components/{device_runtime,device_config,safety_core}/include \
    tests/cpp/test_diagnostics.cpp -o "$tmp/diagnostics"
"$tmp/diagnostics"
