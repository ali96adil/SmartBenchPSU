#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
touch "$tmp/sdkconfig.h"
cat > "$tmp/esp_ota_ops.h" <<'HEADER'
#pragma once
enum { ESP_OK, ESP_FAIL, ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_FACTORY };
struct esp_partition_t { int type; int subtype; };
enum esp_ota_img_states_t { ESP_OTA_IMG_NEW, ESP_OTA_IMG_PENDING_VERIFY,
  ESP_OTA_IMG_VALID, ESP_OTA_IMG_INVALID, ESP_OTA_IMG_ABORTED, ESP_OTA_IMG_UNDEFINED };
const esp_partition_t* esp_ota_get_running_partition();
int esp_ota_get_state_partition(const esp_partition_t*, esp_ota_img_states_t*);
bool esp_ota_check_rollback_is_possible();
int esp_ota_mark_app_valid_cancel_rollback();
int esp_ota_mark_app_invalid_rollback_and_reboot();
HEADER
for mode in default rollback anti; do
  flags=(-UCONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE -UCONFIG_BOOTLOADER_APP_ANTI_ROLLBACK)
  if [[ "$mode" != default ]]; then flags+=(-DCONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE=1); fi
  if [[ "$mode" == anti ]]; then flags+=(-DCONFIG_BOOTLOADER_APP_ANTI_ROLLBACK=1); fi
  g++ -std=c++17 -Wall -Wextra -Werror -pedantic "${flags[@]}" \
    -I"$tmp" -Ifirmware/main -Ifirmware/components/device_runtime/include \
    firmware/components/device_runtime/{ota_trial,ota_policy}.cpp firmware/main/ota_boot.cpp \
    tests/cpp/test_ota_trial.cpp -o "$tmp/test"
  "$tmp/test"
done
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -Ifirmware/components/device_runtime/include \
  firmware/components/device_runtime/{ota_stage,ota_policy}.cpp tests/cpp/test_ota_stage.cpp \
  -o "$tmp/stage"
"$tmp/stage"
