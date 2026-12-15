#include "smartbenchpsu/device_config.hpp"

#include <array>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <limits>

using namespace smartbenchpsu::config;

#define CHECK(condition)                                                       \
  do {                                                                         \
    if (!(condition)) {                                                        \
      std::cerr << "CHECK failed at line " << __LINE__ << ": " #condition     \
                << std::endl;                                                  \
      return 1;                                                                \
    }                                                                          \
  } while (false)

namespace {

void PutU32(std::uint8_t* out, std::uint32_t value) {
  for (std::size_t i = 0; i < 4; ++i) {
    out[i] = static_cast<std::uint8_t>((value >> (i * 8U)) & 0xffU);
  }
}

std::uint32_t Crc32(const std::uint8_t* bytes, std::size_t size) {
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

DeviceConfig Fixture() {
  // Synthetic codec fixture values only; these are not board ratings.
  DeviceConfig config{};
  config.limits = {5.0F, 2.0F, 10.0F, 65.0F, 1234567890123ULL};
  return config;
}

}  // namespace

int main() {
  DeviceConfig defaults{};
  CHECK(defaults.schema_version == kSchemaVersion);
  CHECK(!valid(defaults));
  CHECK(defaults.limits.max_voltage_v == 0.0F);
  CHECK(defaults.limits.max_current_a == 0.0F);
  CHECK(defaults.limits.max_power_w == 0.0F);
  CHECK(defaults.limits.max_temperature_c == 0.0F);
  CHECK(defaults.limits.max_measurement_age_ms == 0U);

  const auto fixture = Fixture();
  CHECK(valid(fixture));
  const auto encoded = encode(fixture);
  CHECK(encoded.size() == kSerializedSize);
  CHECK(encoded[0] == 'S' && encoded[1] == 'B' && encoded[2] == 'P' &&
        encoded[3] == 'C');
  CHECK(encoded[4] == 1U && encoded[5] == 0U);

  DeviceConfig decoded{};
  CHECK(decode(encoded.data(), encoded.size(), decoded) == DecodeStatus::Valid);
  CHECK(valid(decoded));
  CHECK(decoded.limits.max_voltage_v == fixture.limits.max_voltage_v);
  CHECK(decoded.limits.max_current_a == fixture.limits.max_current_a);
  CHECK(decoded.limits.max_power_w == fixture.limits.max_power_w);
  CHECK(decoded.limits.max_temperature_c == fixture.limits.max_temperature_c);
  CHECK(decoded.limits.max_measurement_age_ms ==
        fixture.limits.max_measurement_age_ms);

  CHECK(decode(nullptr, encoded.size(), decoded) == DecodeStatus::Corrupt);
  CHECK(!valid(decoded));
  CHECK(decode(encoded.data(), encoded.size() - 1U, decoded) ==
        DecodeStatus::Corrupt);

  auto corrupted = encoded;
  corrupted[10] ^= 0x40U;
  CHECK(decode(corrupted.data(), corrupted.size(), decoded) ==
        DecodeStatus::Corrupt);
  corrupted = encoded;
  corrupted[0] ^= 0x01U;
  CHECK(decode(corrupted.data(), corrupted.size(), decoded) ==
        DecodeStatus::Corrupt);

  auto future = encoded;
  future[4] = 2U;
  PutU32(future.data() + kSerializedSize - 4U,
         Crc32(future.data(), kSerializedSize - 4U));
  CHECK(decode(future.data(), future.size(), decoded) ==
        DecodeStatus::UnsupportedVersion);
  CHECK(!valid(decoded));

  auto invalid = fixture;
  invalid.limits.max_voltage_v = std::numeric_limits<float>::quiet_NaN();
  CHECK(!valid(invalid));
  const auto invalid_bytes = encode(invalid);
  CHECK(decode(invalid_bytes.data(), invalid_bytes.size(), decoded) ==
        DecodeStatus::InvalidValues);
  CHECK(!valid(decoded));

  invalid = fixture;
  invalid.limits.max_power_w = std::numeric_limits<float>::infinity();
  CHECK(!valid(invalid));
  invalid = fixture;
  invalid.limits.max_measurement_age_ms = 0U;
  CHECK(!valid(invalid));

  std::cout << "Device config codec checks PASS" << std::endl;
  return 0;
}
