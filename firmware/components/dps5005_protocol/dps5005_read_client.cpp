#include "smartbenchpsu/dps5005_read_client.hpp"

#include <array>

namespace smartbenchpsu::dps5005 {
namespace {

ReadResult Failure(ReadStatus status, DecodeStatus decode_status,
                   std::uint8_t attempts) {
  return ReadResult{status, decode_status, Telemetry{}, attempts};
}

}  // namespace

ReadResult ReadStatusRegisters(std::uint8_t address, std::uint32_t timeout_ms,
                               std::uint8_t max_attempts,
                               ExchangeFunction exchange, void* context) {
  if (timeout_ms == 0U || max_attempts == 0U ||
      max_attempts > kMaxReadAttempts || exchange == nullptr) {
    return Failure(ReadStatus::kInvalidArgument,
                   DecodeStatus::kInvalidArgument, 0U);
  }
  const StatusRequest request = BuildStatusRequest(address);
  if (request.status != DecodeStatus::kOk) {
    return Failure(ReadStatus::kInvalidArgument, request.status, 0U);
  }

  for (std::uint8_t attempt = 1U; attempt <= max_attempts; ++attempt) {
    std::array<std::uint8_t, kMaxModbusResponseSize> response{};
    std::size_t response_length = 0U;
    const ExchangeStatus exchange_status = exchange(
        context, request.frame.data(), request.frame.size(), response.data(),
        response.size(), &response_length, timeout_ms);
    if (exchange_status == ExchangeStatus::kTimeout) {
      if (attempt < max_attempts) {
        continue;
      }
      return Failure(ReadStatus::kTimeout, DecodeStatus::kMalformedFrame,
                     attempt);
    }
    if (exchange_status == ExchangeStatus::kDisconnected) {
      return Failure(ReadStatus::kDisconnected, DecodeStatus::kMalformedFrame,
                     attempt);
    }
    if (exchange_status != ExchangeStatus::kOk) {
      return Failure(ReadStatus::kTransportError,
                     DecodeStatus::kMalformedFrame, attempt);
    }
    if (response_length > response.size()) {
      return Failure(ReadStatus::kProtocolError,
                     DecodeStatus::kMalformedFrame, attempt);
    }

    const DecodeResult decoded = DecodeStatusResponse(
        response.data(), response_length, address);
    if (decoded.status == DecodeStatus::kOk) {
      return ReadResult{ReadStatus::kOk, DecodeStatus::kOk,
                        decoded.telemetry, attempt};
    }
    if (decoded.status != DecodeStatus::kBadCrc &&
        decoded.status != DecodeStatus::kMalformedFrame &&
        decoded.status != DecodeStatus::kWrongByteCount) {
      return Failure(ReadStatus::kProtocolError, decoded.status, attempt);
    }
    if (attempt == max_attempts) {
      return Failure(ReadStatus::kProtocolError, decoded.status, attempt);
    }
  }
  return Failure(ReadStatus::kProtocolError, DecodeStatus::kMalformedFrame,
                 max_attempts);
}

}  // namespace smartbenchpsu::dps5005
