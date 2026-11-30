#pragma once

#include "smartbenchpsu/device_config.hpp"

#include "esp_err.h"

namespace smartbenchpsu::config {

enum class LoadStatus : std::uint8_t {
  Unconfigured,
  Valid,
  Corrupt,
  UnsupportedVersion,
  InvalidValues,
  StorageError,
};

struct LoadResult {
  LoadStatus status{LoadStatus::Unconfigured};
  DeviceConfig config{};
  esp_err_t storage_error{ESP_OK};
};

class NvsConfigStore final {
 public:
  esp_err_t initialize() const;
  LoadResult load() const;
  esp_err_t save(const DeviceConfig& config) const;
};

}  // namespace smartbenchpsu::config
