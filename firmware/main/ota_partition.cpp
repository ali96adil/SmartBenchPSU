#include "ota_partition.hpp"
#include "sdkconfig.h"

namespace smartbenchpsu::update {
bool PartitionStage::begin_inactive(std::size_t bytes) {
#if defined(CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE) && !defined(CONFIG_BOOTLOADER_APP_ANTI_ROLLBACK)
  if (!qualified_ || used_ || !bytes || bytes > trust_.capacity) return false;
  used_ = true;
  const auto* running = esp_ota_get_running_partition();
  const auto* boot = esp_ota_get_boot_partition();
  target_ = esp_ota_get_next_update_partition(nullptr);
  esp_ota_img_states_t state{};
  if (!running || !boot || running->address != boot->address || !target_ ||
      target_->type != ESP_PARTITION_TYPE_APP ||
      target_->subtype < ESP_PARTITION_SUBTYPE_APP_OTA_0 ||
      target_->subtype > ESP_PARTITION_SUBTYPE_APP_OTA_15 ||
      target_->address == running->address || bytes > target_->size ||
      esp_ota_get_state_partition(running, &state) != ESP_OK || state != ESP_OTA_IMG_VALID)
    return false;
  total_ = bytes;
  active_ = esp_ota_begin(target_, bytes, &handle_) == ESP_OK;
  return active_;
#else
  (void)bytes;
  return false;
#endif
}

bool PartitionStage::append(const std::uint8_t* data, std::size_t count) {
  if (!active_ || !data || !count || count > total_ - written_ ||
      esp_ota_write(handle_,data,count) != ESP_OK) return false;
  written_ += count;
  return true;
}

bool PartitionStage::read(std::size_t offset, std::uint8_t* data, std::size_t count) {
  return target_ && offset <= total_ && count <= total_ - offset &&
         esp_partition_read(target_,offset,data,count) == ESP_OK;
}

bool PartitionStage::verify_inactive(const Digest& digest, std::size_t bytes, std::uint32_t version) {
  if (!active_ || written_ != total_ || bytes != total_) return false;
  active_ = false;
  if (esp_ota_end(handle_) != ESP_OK) return false;
  VerifiedImage stored;
  verified_ = verify_image(trust_,header_,signature_,*this,stored) == Verification::Verified &&
              stored.digest == digest && stored.version == version && stored.length == bytes;
  return verified_;
}

bool PartitionStage::select_verified() {
  if (!verified_) return false;
  verified_ = false;
  return esp_ota_set_boot_partition(target_) == ESP_OK;
}

bool PartitionStage::abandon_inactive() {
  verified_ = false;
  if (!active_) return true;
  active_ = false;
  return esp_ota_abort(handle_) == ESP_OK;
}
}  // namespace smartbenchpsu::update
