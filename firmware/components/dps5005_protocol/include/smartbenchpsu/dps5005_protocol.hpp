#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace smartbenchpsu::dps5005 {

constexpr std::uint16_t kModelCode = 5005;
constexpr std::size_t kStatusRegisterCount = 13;
constexpr std::size_t kStatusResponseSize = 31;

enum class DecodeStatus : std::uint8_t {
  kOk,
  kInvalidArgument,
  kMalformedFrame,
  kBadCrc,
  kWrongAddress,
  kWrongFunction,
  kDeviceException,
  kWrongByteCount,
  kUnsupportedModel,
};

enum class Protection : std::uint8_t {
  kNormal,
  kOverVoltage,
  kOverCurrent,
  kOverPower,
  kUnknown,
};

enum class RegulationMode : std::uint8_t {
  kCv,
  kCc,
  kUnknown,
};

struct StatusRequest {
  DecodeStatus status;
  std::array<std::uint8_t, 8> frame;
};

struct Telemetry {
  std::uint8_t address{};
  std::uint16_t model_code{};
  std::uint16_t firmware_raw{};
  double firmware_version{};
  double set_voltage_v{};
  double set_current_a{};
  double output_voltage_v{};
  double output_current_a{};
  double input_voltage_v{};
  std::uint16_t reported_power_raw{};
  double derived_power_w{};
  std::uint16_t key_locked_raw{};
  bool key_locked_known{};
  bool key_locked{};
  Protection protection{Protection::kUnknown};
  std::uint16_t protection_raw{};
  RegulationMode mode{RegulationMode::kUnknown};
  std::uint16_t mode_raw{};
  std::uint16_t output_raw{};
  bool output_known{};
  bool output_enabled{};
  std::uint16_t backlight_raw{};
};

struct DecodeResult {
  DecodeStatus status;
  Telemetry telemetry;
};

std::uint16_t Crc16Modbus(const std::uint8_t* data, std::size_t length);
StatusRequest BuildStatusRequest(std::uint8_t address);
DecodeResult DecodeStatusResponse(const std::uint8_t* frame,
                                  std::size_t length,
                                  std::uint8_t expected_address);

}  // namespace smartbenchpsu::dps5005
