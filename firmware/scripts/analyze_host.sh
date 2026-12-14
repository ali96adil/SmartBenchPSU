#!/usr/bin/env bash
# Run the GCC analyzer during compilation. Syntax-only checks skip its passes.
set -euo pipefail
cd "$(dirname "$0")/../components"
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
for source in safety_core/*.cpp device_runtime/*.cpp dps5005_protocol/*.cpp \
              device_config/config_codec.cpp device_config/hardware_profile.cpp; do
  echo "Analyzing $source"
  g++ -std=c++17 -Wall -Wextra -Werror -pedantic -fanalyzer \
    -Idevice_runtime/include -Idps5005_protocol/include \
    -Isafety_core/include -Idevice_config/include \
    -c "$source" -o "$out/$(basename "$source").o"
done
