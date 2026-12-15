#include "smartbenchpsu/nvs_config_store.hpp"

#include "nvs.h"
#include "nvs_flash.h"

#include <array>

namespace smartbenchpsu::config {
namespace {

constexpr char kNamespace[] = "sb_config";
constexpr char kBlobKey[] = "config_v1";

LoadResult storage_failure(esp_err_t error) {
  LoadResult result{};
  result.status = LoadStatus::StorageError;
  result.storage_error = error;
  return result;
}

}  // namespace

esp_err_t NvsConfigStore::initialize() const {
  // Deliberately do not erase NVS on version/space errors. An automatic erase
  // could destroy unrelated credentials or recovery metadata.
  return nvs_flash_init();
}

LoadResult NvsConfigStore::load() const {
  nvs_handle_t handle = 0;
  esp_err_t error = nvs_open(kNamespace, NVS_READONLY, &handle);
  if (error == ESP_ERR_NVS_NOT_FOUND) {
    return {};
  }
  if (error != ESP_OK) {
    return storage_failure(error);
  }

  std::size_t length = 0;
  error = nvs_get_blob(handle, kBlobKey, nullptr, &length);
  if (error == ESP_ERR_NVS_NOT_FOUND) {
    nvs_close(handle);
    return {};
  }
  if (error != ESP_OK) {
    nvs_close(handle);
    return storage_failure(error);
  }
  if (length != kSerializedSize) {
    nvs_close(handle);
    LoadResult result{};
    result.status = LoadStatus::Corrupt;
    return result;
  }

  std::array<std::uint8_t, kSerializedSize> bytes{};
  error = nvs_get_blob(handle, kBlobKey, bytes.data(), &length);
  nvs_close(handle);
  if (error != ESP_OK) {
    return storage_failure(error);
  }

  LoadResult result{};
  switch (decode(bytes.data(), bytes.size(), result.config)) {
    case DecodeStatus::Valid:
      result.status = LoadStatus::Valid;
      break;
    case DecodeStatus::Corrupt:
      result.status = LoadStatus::Corrupt;
      break;
    case DecodeStatus::UnsupportedVersion:
      result.status = LoadStatus::UnsupportedVersion;
      break;
    case DecodeStatus::InvalidValues:
      result.status = LoadStatus::InvalidValues;
      break;
  }
  return result;
}

esp_err_t NvsConfigStore::save(const DeviceConfig& config) const {
  if (!valid(config)) {
    return ESP_ERR_INVALID_ARG;
  }

  const auto bytes = encode(config);
  nvs_handle_t handle = 0;
  esp_err_t error = nvs_open(kNamespace, NVS_READWRITE, &handle);
  if (error != ESP_OK) {
    return error;
  }
  error = nvs_set_blob(handle, kBlobKey, bytes.data(), bytes.size());
  if (error == ESP_OK) {
    error = nvs_commit(handle);
  }
  nvs_close(handle);
  return error;
}

}  // namespace smartbenchpsu::config
