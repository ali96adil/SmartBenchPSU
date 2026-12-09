#include "smartbenchpsu/dps5005_read_client.hpp"

#include <array>
#include <cstdint>
#include <iostream>

using namespace smartbenchpsu::dps5005;

#define CHECK(condition)                                                       \
  do {                                                                         \
    if (!(condition)) {                                                        \
      std::cerr << "CHECK failed at line " << __LINE__ << ": " #condition     \
                << std::endl;                                                  \
      return 1;                                                                \
    }                                                                          \
  } while (false)

namespace {

constexpr std::size_t kResponseLength = 31U;

struct ExchangeFixture {
  std::array<ExchangeStatus, 5> statuses{};
  std::uint8_t status_count{};
  std::uint8_t calls{};
  std::uint16_t model{5005U};
  bool corrupt_crc{};
};

void PutWord(std::array<std::uint8_t, kResponseLength>* frame,
             std::size_t index, std::uint16_t value) {
  const std::size_t offset = 3U + index * 2U;
  (*frame)[offset] = static_cast<std::uint8_t>(value >> 8U);
  (*frame)[offset + 1U] = static_cast<std::uint8_t>(value & 0xFFU);
}

ExchangeStatus Exchange(void* context, const std::uint8_t* request,
                        std::size_t request_length, std::uint8_t* response,
                        std::size_t response_capacity,
                        std::size_t* response_length,
                        std::uint32_t timeout_ms) {
  auto* fixture = static_cast<ExchangeFixture*>(context);
  ++fixture->calls;
  if (request == nullptr || request_length != 8U || response == nullptr ||
      response_capacity < kResponseLength || response_length == nullptr ||
      timeout_ms != 75U) {
    return ExchangeStatus::kError;
  }
  const auto request_crc = Crc16Modbus(request, request_length - 2U);
  if (request[0] != 1U || request[1] != 0x03U || request[2] != 0U ||
      request[3] != 0U || request[4] != 0U || request[5] != 13U ||
      request[6] != static_cast<std::uint8_t>(request_crc & 0xFFU) ||
      request[7] != static_cast<std::uint8_t>(request_crc >> 8U)) {
    return ExchangeStatus::kError;
  }
  const auto index = static_cast<std::size_t>(fixture->calls - 1U);
  const ExchangeStatus status = index < fixture->status_count
                                    ? fixture->statuses[index]
                                    : ExchangeStatus::kOk;
  if (status != ExchangeStatus::kOk) {
    return status;
  }

  std::array<std::uint8_t, kResponseLength> frame{};
  frame[0] = 1U;
  frame[1] = 0x03U;
  frame[2] = 26U;
  const std::array<std::uint16_t, 13> words{
      2400U, 1500U, 500U, 1250U, 9999U, 1200U, 1U,
      0U,    1U,    0U,   3U,    fixture->model, 17U,
  };
  for (std::size_t i = 0; i < words.size(); ++i) {
    PutWord(&frame, i, words[i]);
  }
  const std::uint16_t crc = Crc16Modbus(frame.data(), frame.size() - 2U);
  frame[frame.size() - 2U] = static_cast<std::uint8_t>(crc & 0xFFU);
  frame[frame.size() - 1U] = static_cast<std::uint8_t>(crc >> 8U);
  if (fixture->corrupt_crc) {
    frame.back() ^= 0x01U;
  }
  for (std::size_t i = 0; i < frame.size(); ++i) {
    response[i] = frame[i];
  }
  *response_length = frame.size();
  return ExchangeStatus::kOk;
}

}  // namespace

int main() {
  ExchangeFixture delayed{};
  delayed.statuses = {ExchangeStatus::kTimeout, ExchangeStatus::kOk,
                      ExchangeStatus::kOk, ExchangeStatus::kOk,
                      ExchangeStatus::kOk};
  delayed.status_count = 2U;
  auto result = ReadStatusRegisters(1U, 75U, 3U, Exchange, &delayed);
  CHECK(result.status == ReadStatus::kOk);
  CHECK(result.decode_status == DecodeStatus::kOk);
  CHECK(result.attempts == 2U);
  CHECK(delayed.calls == 2U);
  CHECK(result.telemetry.reported_power_raw == 9999U);

  ExchangeFixture disconnected{};
  disconnected.statuses[0] = ExchangeStatus::kDisconnected;
  disconnected.status_count = 1U;
  result = ReadStatusRegisters(1U, 75U, 5U, Exchange, &disconnected);
  CHECK(result.status == ReadStatus::kDisconnected);
  CHECK(result.attempts == 1U);
  CHECK(disconnected.calls == 1U);

  ExchangeFixture bad_crc{};
  bad_crc.corrupt_crc = true;
  result = ReadStatusRegisters(1U, 75U, 2U, Exchange, &bad_crc);
  CHECK(result.status == ReadStatus::kProtocolError);
  CHECK(result.decode_status == DecodeStatus::kBadCrc);
  CHECK(result.attempts == 2U);
  CHECK(bad_crc.calls == 2U);

  ExchangeFixture wrong_model{};
  wrong_model.model = 5015U;
  result = ReadStatusRegisters(1U, 75U, 5U, Exchange, &wrong_model);
  CHECK(result.status == ReadStatus::kProtocolError);
  CHECK(result.decode_status == DecodeStatus::kUnsupportedModel);
  CHECK(result.attempts == 1U);
  CHECK(wrong_model.calls == 1U);

  ExchangeFixture exhausted{};
  exhausted.statuses.fill(ExchangeStatus::kTimeout);
  exhausted.status_count = kMaxReadAttempts;
  result = ReadStatusRegisters(1U, 75U, kMaxReadAttempts, Exchange, &exhausted);
  CHECK(result.status == ReadStatus::kTimeout);
  CHECK(result.attempts == kMaxReadAttempts);
  CHECK(exhausted.calls == kMaxReadAttempts);

  ExchangeFixture unused{};
  CHECK(ReadStatusRegisters(1U, 0U, 1U, Exchange, &unused).status ==
        ReadStatus::kInvalidArgument);
  CHECK(ReadStatusRegisters(1U, 75U, 0U, Exchange, &unused).status ==
        ReadStatus::kInvalidArgument);
  CHECK(ReadStatusRegisters(1U, 75U, 6U, Exchange, &unused).status ==
        ReadStatus::kInvalidArgument);
  CHECK(ReadStatusRegisters(1U, 75U, 1U, nullptr, &unused).status ==
        ReadStatus::kInvalidArgument);
  CHECK(ReadStatusRegisters(0U, 75U, 1U, Exchange, &unused).status ==
        ReadStatus::kInvalidArgument);
  CHECK(unused.calls == 0U);

  std::cout << "DPS5005 read-only client checks PASS" << std::endl;
  return 0;
}
