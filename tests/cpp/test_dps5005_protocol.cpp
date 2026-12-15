#include "smartbenchpsu/dps5005_protocol.hpp"

#include <array>
#include <cmath>
#include <cstdint>
#include <iostream>

using smartbenchpsu::dps5005::BuildStatusRequest;
using smartbenchpsu::dps5005::Crc16Modbus;
using smartbenchpsu::dps5005::DecodeStatus;
using smartbenchpsu::dps5005::DecodeStatusResponse;
using smartbenchpsu::dps5005::Protection;
using smartbenchpsu::dps5005::RegulationMode;
using smartbenchpsu::dps5005::kStatusResponseSize;

#define CHECK(condition)                                                       \
  do {                                                                         \
    if (!(condition)) {                                                        \
      std::cerr << "CHECK failed at line " << __LINE__ << ": " #condition     \
                << std::endl;                                                  \
      return 1;                                                                \
    }                                                                          \
  } while (false)

namespace {

void WriteWord(std::array<std::uint8_t, kStatusResponseSize>* frame,
               std::size_t index, std::uint16_t value) {
  const std::size_t offset = 3U + (index * 2U);
  (*frame)[offset] = static_cast<std::uint8_t>((value >> 8U) & 0xFFU);
  (*frame)[offset + 1U] = static_cast<std::uint8_t>(value & 0xFFU);
}

void SetCrc(std::array<std::uint8_t, kStatusResponseSize>* frame) {
  const std::uint16_t crc = Crc16Modbus(frame->data(), frame->size() - 2U);
  (*frame)[frame->size() - 2U] = static_cast<std::uint8_t>(crc & 0xFFU);
  (*frame)[frame->size() - 1U] = static_cast<std::uint8_t>((crc >> 8U) & 0xFFU);
}

std::array<std::uint8_t, kStatusResponseSize> MakeResponse() {
  std::array<std::uint8_t, kStatusResponseSize> frame{};
  frame[0] = 1U;
  frame[1] = 0x03U;
  frame[2] = 26U;
  const std::array<std::uint16_t, 13> words{
      2400U, 1500U, 500U, 1250U, 9999U, 1200U, 1U,
      0U,    1U,    1U,   3U,    5005U, 17U,
  };
  for (std::size_t index = 0; index < words.size(); ++index) {
    WriteWord(&frame, index, words[index]);
  }
  SetCrc(&frame);
  return frame;
}

}  // namespace

int main() {
  const std::array<std::uint8_t, 9> crc_input{
      '1', '2', '3', '4', '5', '6', '7', '8', '9'};
  CHECK(Crc16Modbus(crc_input.data(), crc_input.size()) == 0x4B37U);

  const auto request = BuildStatusRequest(1U);
  const std::array<std::uint8_t, 8> expected_request{
      0x01U, 0x03U, 0x00U, 0x00U, 0x00U, 0x0DU, 0x84U, 0x0FU};
  CHECK(request.status == DecodeStatus::kOk);
  CHECK(request.frame == expected_request);
  CHECK(BuildStatusRequest(0U).status == DecodeStatus::kInvalidArgument);

  auto response = MakeResponse();
  auto decoded = DecodeStatusResponse(response.data(), response.size(), 1U);
  CHECK(decoded.status == DecodeStatus::kOk);
  CHECK(decoded.telemetry.model_code == 5005U);
  CHECK(decoded.telemetry.firmware_raw == 17U);
  CHECK(std::abs(decoded.telemetry.firmware_version - 1.7) < 1e-9);
  CHECK(std::abs(decoded.telemetry.set_voltage_v - 24.0) < 1e-9);
  CHECK(std::abs(decoded.telemetry.set_current_a - 1.5) < 1e-9);
  CHECK(std::abs(decoded.telemetry.output_voltage_v - 5.0) < 1e-9);
  CHECK(std::abs(decoded.telemetry.output_current_a - 1.25) < 1e-9);
  CHECK(decoded.telemetry.reported_power_raw == 9999U);
  CHECK(std::abs(decoded.telemetry.derived_power_w - 6.25) < 1e-9);
  CHECK(decoded.telemetry.key_locked_known);
  CHECK(decoded.telemetry.key_locked);
  CHECK(decoded.telemetry.protection == Protection::kNormal);
  CHECK(decoded.telemetry.mode == RegulationMode::kCc);
  CHECK(decoded.telemetry.output_known);
  CHECK(decoded.telemetry.output_enabled);

  auto corrupt = response;
  corrupt.back() ^= 0x01U;
  CHECK(DecodeStatusResponse(corrupt.data(), corrupt.size(), 1U).status ==
        DecodeStatus::kBadCrc);
  CHECK(DecodeStatusResponse(response.data(), response.size(), 2U).status ==
        DecodeStatus::kWrongAddress);
  CHECK(DecodeStatusResponse(response.data(), response.size() - 1U, 1U).status ==
        DecodeStatus::kBadCrc);

  auto wrong_function = response;
  wrong_function[1] = 0x04U;
  SetCrc(&wrong_function);
  CHECK(DecodeStatusResponse(wrong_function.data(), wrong_function.size(), 1U).status ==
        DecodeStatus::kWrongFunction);

  auto wrong_byte_count = response;
  wrong_byte_count[2] = 24U;
  SetCrc(&wrong_byte_count);
  CHECK(DecodeStatusResponse(wrong_byte_count.data(), wrong_byte_count.size(), 1U).status ==
        DecodeStatus::kWrongByteCount);

  auto unsupported_model = response;
  WriteWord(&unsupported_model, 11U, 5015U);
  SetCrc(&unsupported_model);
  CHECK(DecodeStatusResponse(unsupported_model.data(), unsupported_model.size(), 1U).status ==
        DecodeStatus::kUnsupportedModel);

  // Never infer protection from just the high or low byte.
  for (const auto raw : {0x0001U, 0x0100U, 0x0101U}) {
    auto frame = response;
    WriteWord(&frame, 7U, raw);
    SetCrc(&frame);
    const auto status = DecodeStatusResponse(frame.data(), frame.size(), 1U);
    CHECK(status.status == DecodeStatus::kOk);
    CHECK(status.telemetry.protection_raw == raw);
    CHECK(status.telemetry.protection ==
          (raw == 1U ? Protection::kOverVoltage : Protection::kUnknown));
  }

  auto unknown_states = response;
  WriteWord(&unknown_states, 6U, 9U);
  WriteWord(&unknown_states, 7U, 7U);
  WriteWord(&unknown_states, 8U, 8U);
  WriteWord(&unknown_states, 9U, 2U);
  SetCrc(&unknown_states);
  const auto unknown_decoded =
      DecodeStatusResponse(unknown_states.data(), unknown_states.size(), 1U);
  CHECK(unknown_decoded.status == DecodeStatus::kOk);
  CHECK(!unknown_decoded.telemetry.key_locked_known);
  CHECK(unknown_decoded.telemetry.protection == Protection::kUnknown);
  CHECK(unknown_decoded.telemetry.mode == RegulationMode::kUnknown);
  CHECK(!unknown_decoded.telemetry.output_known);

  std::array<std::uint8_t, 5> exception_frame{1U, 0x83U, 2U, 0U, 0U};
  const auto exception_crc = Crc16Modbus(exception_frame.data(), 3U);
  exception_frame[3] = static_cast<std::uint8_t>(exception_crc & 0xFFU);
  exception_frame[4] = static_cast<std::uint8_t>((exception_crc >> 8U) & 0xFFU);
  CHECK(DecodeStatusResponse(exception_frame.data(), exception_frame.size(), 1U).status ==
        DecodeStatus::kDeviceException);
  const std::array<std::uint8_t, 3> too_short{1U, 0x03U, 0U};
  CHECK(DecodeStatusResponse(too_short.data(), too_short.size(), 1U).status ==
        DecodeStatus::kMalformedFrame);

  CHECK(DecodeStatusResponse(nullptr, 0U, 1U).status ==
        DecodeStatus::kInvalidArgument);

  // Deterministic arbitrary-frame corpus; pointers remain inside the fixed buffer.
  std::uint32_t random_state = 0x51A7E5U;
  for (std::size_t sample = 0U; sample < 4096U; ++sample) {
    std::array<std::uint8_t, 64> bytes{};
    for (auto& byte : bytes) {
      random_state = random_state * 1664525U + 1013904223U;
      byte = static_cast<std::uint8_t>((random_state >> 24U) & 0xFFU);
    }
    const std::size_t length = sample % (bytes.size() + 1U);
    const auto fuzzed = DecodeStatusResponse(bytes.data(), length, 1U);
    CHECK(static_cast<unsigned int>(fuzzed.status) <=
          static_cast<unsigned int>(DecodeStatus::kUnsupportedModel));
  }
  std::cout << "DPS5005 host protocol checks PASS" << std::endl;
  return 0;
}
