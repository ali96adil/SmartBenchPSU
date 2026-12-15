#pragma once

#include "smartbenchpsu/safety_core.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

namespace smartbenchpsu::config {

constexpr std::uint16_t kSchemaVersion = 1;
constexpr std::size_t kSerializedSize = 36;

// A zero-valued default is intentionally unconfigured. The persistent schema
// contains only safety limits; output state and credentials are not persisted.
struct DeviceConfig {
  std::uint16_t schema_version{kSchemaVersion};
  SafetyLimits limits{};
};

enum class DecodeStatus : std::uint8_t {
  Valid,
  Corrupt,
  UnsupportedVersion,
  InvalidValues,
};

bool valid(const DeviceConfig& config);
std::array<std::uint8_t, kSerializedSize> encode(const DeviceConfig& config);
DecodeStatus decode(const std::uint8_t* bytes, std::size_t size,
                    DeviceConfig& config);

}  // namespace smartbenchpsu::config
