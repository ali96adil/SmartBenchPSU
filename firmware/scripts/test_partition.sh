#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
touch "$tmp/sdkconfig.h"
cat >"$tmp/esp_ota_ops.h" <<'HEADER'
#pragma once
#include <cstddef>
enum { ESP_OK, ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_OTA_0=16,
       ESP_PARTITION_SUBTYPE_APP_OTA_15=31 };
enum esp_ota_img_states_t { ESP_OTA_IMG_VALID, ESP_OTA_IMG_PENDING_VERIFY };
using esp_ota_handle_t = unsigned;
struct esp_partition_t { int address, type, subtype; std::size_t size; };
using Part = const esp_partition_t*;
Part esp_ota_get_running_partition();
Part esp_ota_get_boot_partition();
Part esp_ota_get_next_update_partition(Part);
int esp_ota_get_state_partition(Part,esp_ota_img_states_t*);
int esp_ota_begin(Part,std::size_t,unsigned*);
int esp_ota_write(unsigned,const void*,std::size_t);
int esp_ota_end(unsigned);
int esp_partition_read(Part,std::size_t,void*,std::size_t);
int esp_ota_set_boot_partition(Part);
int esp_ota_abort(unsigned);
HEADER
for mode in locked enabled; do
  flags=(-UCONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE)
  if [[ "$mode" == enabled ]]; then flags+=(-DCONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE=1); fi
  g++ -std=c++17 -Wall -Wextra -Werror -pedantic "${flags[@]}" -I"$tmp" -Ifirmware/main \
    -Ifirmware/components/device_runtime/include firmware/main/ota_partition.cpp \
    tests/cpp/test_partition.cpp -o "$tmp/test"
  "$tmp/test"
done
