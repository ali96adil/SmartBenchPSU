#include "ota_boot.hpp"
#include "sdkconfig.h"
#include "esp_ota_ops.h"

namespace smartbenchpsu::update {

Image EspBootPort::running() const {
  const auto* app = esp_ota_get_running_partition();
  if (!app || app->type != ESP_PARTITION_TYPE_APP) return Image::Unknown;
  if (app->subtype == ESP_PARTITION_SUBTYPE_APP_FACTORY) return Image::Factory;
  esp_ota_img_states_t state{};
  if (esp_ota_get_state_partition(app, &state) != ESP_OK) return Image::Unknown;
  if (state == ESP_OTA_IMG_VALID) return Image::Valid;
  if (state == ESP_OTA_IMG_PENDING_VERIFY) return Image::Pending;
  return Image::Unknown;
}

const char* image_name(Image image) {
  switch (image) {
    case Image::Factory: return "factory";
    case Image::Valid: return "valid";
    case Image::Pending: return "pending";
    default: return "unknown";
  }
}

// Require bootloader rollback support and separately qualified recovery.
// Anti-rollback/eFuse updates are outside this adapter's scope.
#if defined(CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE) && !defined(CONFIG_BOOTLOADER_APP_ANTI_ROLLBACK)
bool EspBootPort::recovery_available() const {
  return qualified_ && running() == Image::Pending && esp_ota_check_rollback_is_possible();
}
bool EspBootPort::confirm() {
  return recovery_available() && esp_ota_mark_app_valid_cancel_rollback() == ESP_OK;
}
bool EspBootPort::request_rollback() {
  return recovery_available() && esp_ota_mark_app_invalid_rollback_and_reboot() == ESP_OK;
}
#else
bool EspBootPort::recovery_available() const { return false; }
bool EspBootPort::confirm() { return false; }
bool EspBootPort::request_rollback() { return false; }
#endif

}  // namespace smartbenchpsu::update
