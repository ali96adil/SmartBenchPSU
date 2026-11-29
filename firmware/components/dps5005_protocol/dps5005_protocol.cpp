#include "smartbenchpsu/dps5005_protocol.hpp"

namespace smartbenchpsu::dps5005 {
namespace {

std::uint16_t ReadWord(const std::uint8_t* data) {
  return static_cast<std::uint16_t>(
      (static_cast<std::uint16_t>(data[0]) << 8U) |
      static_cast<std::uint16_t>(data[1]));
}

DecodeResult Failure(DecodeStatus status) {
  return DecodeResult{status, Telemetry{}};
}

}  // namespace

std::uint16_t Crc16Modbus(const std::uint8_t* data, std::size_t length) {
  if (data == nullptr && length != 0U) {
    return 0U;
  }
  std::uint16_t crc = 0xFFFFU;
  for (std::size_t index = 0; index < length; ++index) {
    crc ^= data[index];
    for (unsigned bit = 0; bit < 8U; ++bit) {
      crc = (crc & 1U) != 0U
                ? static_cast<std::uint16_t>((crc >> 1U) ^ 0xA001U)
                : static_cast<std::uint16_t>(crc >> 1U);
    }
  }
  return crc;
}

StatusRequest BuildStatusRequest(std::uint8_t address) {
  if (address == 0U || address > 247U) {
    return StatusRequest{DecodeStatus::kInvalidArgument, {}};
  }
  std::array<std::uint8_t, 8> frame{address, 0x03U, 0x00U, 0x00U,
                                    0x00U, 0x0DU, 0x00U, 0x00U};
  const std::uint16_t crc = Crc16Modbus(frame.data(), 6U);
  frame[6] = static_cast<std::uint8_t>(crc & 0xFFU);
  frame[7] = static_cast<std::uint8_t>((crc >> 8U) & 0xFFU);
  return StatusRequest{DecodeStatus::kOk, frame};
}

DecodeResult DecodeStatusResponse(const std::uint8_t* frame,
                                  std::size_t length,
                                  std::uint8_t expected_address) {
  if (frame == nullptr || expected_address == 0U || expected_address > 247U) {
    return Failure(DecodeStatus::kInvalidArgument);
  }
  if (length < 5U) {
    return Failure(DecodeStatus::kMalformedFrame);
  }
  const std::uint16_t expected_crc = Crc16Modbus(frame, length - 2U);
  const std::uint16_t received_crc =
      static_cast<std::uint16_t>(frame[length - 2U]) |
      static_cast<std::uint16_t>(static_cast<std::uint16_t>(frame[length - 1U]) << 8U);
  if (expected_crc != received_crc) {
    return Failure(DecodeStatus::kBadCrc);
  }
  if (frame[0] != expected_address) {
    return Failure(DecodeStatus::kWrongAddress);
  }
  if (frame[1] == 0x83U) {
    return Failure(DecodeStatus::kDeviceException);
  }
  if (frame[1] != 0x03U) {
    return Failure(DecodeStatus::kWrongFunction);
  }
  if (length != kStatusResponseSize || frame[2] != 26U) {
    return Failure(DecodeStatus::kWrongByteCount);
  }

  std::array<std::uint16_t, kStatusRegisterCount> registers{};
  for (std::size_t index = 0; index < registers.size(); ++index) {
    registers[index] = ReadWord(&frame[3U + (index * 2U)]);
  }
  if (registers[11] != kModelCode) {
    return Failure(DecodeStatus::kUnsupportedModel);
  }

  const double voltage = static_cast<double>(registers[2]) / 100.0;
  const double current = static_cast<double>(registers[3]) / 1000.0;
  Telemetry telemetry{};
  telemetry.address = expected_address;
  telemetry.model_code = registers[11];
  telemetry.firmware_raw = registers[12];
  telemetry.firmware_version = static_cast<double>(registers[12]) / 10.0;
  telemetry.set_voltage_v = static_cast<double>(registers[0]) / 100.0;
  telemetry.set_current_a = static_cast<double>(registers[1]) / 1000.0;
  telemetry.output_voltage_v = voltage;
  telemetry.output_current_a = current;
  telemetry.input_voltage_v = static_cast<double>(registers[5]) / 100.0;
  telemetry.reported_power_raw = registers[4];
  telemetry.derived_power_w = voltage * current;
  telemetry.key_locked_raw = registers[6];
  telemetry.key_locked_known = registers[6] <= 1U;
  telemetry.key_locked = registers[6] == 1U;
  telemetry.protection_raw = registers[7];
  switch (registers[7]) {
    case 0U:
      telemetry.protection = Protection::kNormal;
      break;
    case 1U:
      telemetry.protection = Protection::kOverVoltage;
      break;
    case 2U:
      telemetry.protection = Protection::kOverCurrent;
      break;
    case 3U:
      telemetry.protection = Protection::kOverPower;
      break;
    default:
      telemetry.protection = Protection::kUnknown;
      break;
  }
  telemetry.mode_raw = registers[8];
  if (registers[8] == 0U) {
    telemetry.mode = RegulationMode::kCv;
  } else if (registers[8] == 1U) {
    telemetry.mode = RegulationMode::kCc;
  }
  telemetry.output_raw = registers[9];
  telemetry.output_known = registers[9] <= 1U;
  telemetry.output_enabled = registers[9] == 1U;
  telemetry.backlight_raw = registers[10];
  return DecodeResult{DecodeStatus::kOk, telemetry};
}

}  // namespace smartbenchpsu::dps5005
