#include "smartbenchpsu/device_config.hpp"

#include <cmath>
#include <cstring>
#include <limits>

namespace smartbenchpsu::config {
namespace {

constexpr std::array<std::uint8_t, 4> kMagic{'S', 'B', 'P', 'C'};
constexpr std::size_t kPayloadSize = 24;
constexpr std::size_t kChecksumOffset = kSerializedSize - 4;

static_assert(sizeof(float) == sizeof(std::uint32_t),
              "config codec requires 32-bit float");
static_assert(std::numeric_limits<float>::is_iec559,
              "config codec requires IEEE-754 float");

void put_u16(std::uint8_t* out, std::uint16_t value) {
  out[0] = static_cast<std::uint8_t>(value & 0xffU);
  out[1] = static_cast<std::uint8_t>((value >> 8U) & 0xffU);
}

std::uint16_t get_u16(const std::uint8_t* in) {
  return static_cast<std::uint16_t>(in[0]) |
         static_cast<std::uint16_t>(static_cast<std::uint16_t>(in[1]) << 8U);
}

void put_u32(std::uint8_t* out, std::uint32_t value) {
  for (std::size_t i = 0; i < 4; ++i) {
    out[i] = static_cast<std::uint8_t>((value >> (i * 8U)) & 0xffU);
  }
}

std::uint32_t get_u32(const std::uint8_t* in) {
  std::uint32_t value = 0;
  for (std::size_t i = 0; i < 4; ++i) {
    value |= static_cast<std::uint32_t>(in[i]) << (i * 8U);
  }
  return value;
}

void put_u64(std::uint8_t* out, std::uint64_t value) {
  for (std::size_t i = 0; i < 8; ++i) {
    out[i] = static_cast<std::uint8_t>((value >> (i * 8U)) & 0xffU);
  }
}

std::uint64_t get_u64(const std::uint8_t* in) {
  std::uint64_t value = 0;
  for (std::size_t i = 0; i < 8; ++i) {
    value |= static_cast<std::uint64_t>(in[i]) << (i * 8U);
  }
  return value;
}

void put_float(std::uint8_t* out, float value) {
  std::uint32_t bits = 0;
  std::memcpy(&bits, &value, sizeof(bits));
  put_u32(out, bits);
}

float get_float(const std::uint8_t* in) {
  const std::uint32_t bits = get_u32(in);
  float value = 0.0F;
  std::memcpy(&value, &bits, sizeof(value));
  return value;
}

std::uint32_t crc32(const std::uint8_t* bytes, std::size_t size) {
  std::uint32_t crc = 0xffffffffU;
  for (std::size_t i = 0; i < size; ++i) {
    crc ^= bytes[i];
    for (int bit = 0; bit < 8; ++bit) {
      const std::uint32_t mask = 0U - (crc & 1U);
      crc = (crc >> 1U) ^ (0xedb88320U & mask);
    }
  }
  return ~crc;
}

}  // namespace

bool valid(const DeviceConfig& config) {
  const auto& limits = config.limits;
  return config.schema_version == kSchemaVersion &&
         std::isfinite(limits.max_voltage_v) && limits.max_voltage_v > 0.0F &&
         std::isfinite(limits.max_current_a) && limits.max_current_a > 0.0F &&
         std::isfinite(limits.max_power_w) && limits.max_power_w > 0.0F &&
         std::isfinite(limits.max_temperature_c) &&
         limits.max_temperature_c > 0.0F &&
         limits.max_measurement_age_ms > 0;
}

std::array<std::uint8_t, kSerializedSize> encode(const DeviceConfig& config) {
  std::array<std::uint8_t, kSerializedSize> bytes{};
  std::memcpy(bytes.data(), kMagic.data(), kMagic.size());
  put_u16(bytes.data() + 4, config.schema_version);
  put_u16(bytes.data() + 6, static_cast<std::uint16_t>(kPayloadSize));
  put_float(bytes.data() + 8, config.limits.max_voltage_v);
  put_float(bytes.data() + 12, config.limits.max_current_a);
  put_float(bytes.data() + 16, config.limits.max_power_w);
  put_float(bytes.data() + 20, config.limits.max_temperature_c);
  put_u64(bytes.data() + 24, config.limits.max_measurement_age_ms);
  put_u32(bytes.data() + kChecksumOffset, crc32(bytes.data(), kChecksumOffset));
  return bytes;
}

DecodeStatus decode(const std::uint8_t* bytes, std::size_t size,
                    DeviceConfig& config) {
  config = DeviceConfig{};
  if (bytes == nullptr || size != kSerializedSize ||
      std::memcmp(bytes, kMagic.data(), kMagic.size()) != 0 ||
      get_u16(bytes + 6) != kPayloadSize ||
      get_u32(bytes + kChecksumOffset) != crc32(bytes, kChecksumOffset)) {
    return DecodeStatus::Corrupt;
  }

  const std::uint16_t version = get_u16(bytes + 4);
  if (version != kSchemaVersion) {
    return DecodeStatus::UnsupportedVersion;
  }

  DeviceConfig decoded{};
  decoded.schema_version = version;
  decoded.limits.max_voltage_v = get_float(bytes + 8);
  decoded.limits.max_current_a = get_float(bytes + 12);
  decoded.limits.max_power_w = get_float(bytes + 16);
  decoded.limits.max_temperature_c = get_float(bytes + 20);
  decoded.limits.max_measurement_age_ms = get_u64(bytes + 24);
  if (!valid(decoded)) {
    return DecodeStatus::InvalidValues;
  }
  config = decoded;
  return DecodeStatus::Valid;
}

}  // namespace smartbenchpsu::config
