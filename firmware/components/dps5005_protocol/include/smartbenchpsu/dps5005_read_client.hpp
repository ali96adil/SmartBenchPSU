#pragma once

#include "smartbenchpsu/dps5005_protocol.hpp"

#include <cstddef>
#include <cstdint>

namespace smartbenchpsu::dps5005 {

constexpr std::uint8_t kMaxReadAttempts = 5;
constexpr std::size_t kMaxModbusResponseSize = 256;

enum class ExchangeStatus : std::uint8_t {
  kOk,
  kTimeout,
  kDisconnected,
  kError,
};

using ExchangeFunction = ExchangeStatus (*)(
    void* context, const std::uint8_t* request, std::size_t request_length,
    std::uint8_t* response, std::size_t response_capacity,
    std::size_t* response_length, std::uint32_t timeout_ms);

enum class ReadStatus : std::uint8_t {
  kOk,
  kInvalidArgument,
  kTimeout,
  kDisconnected,
  kTransportError,
  kProtocolError,
};

struct ReadResult {
  ReadStatus status{ReadStatus::kInvalidArgument};
  DecodeStatus decode_status{DecodeStatus::kInvalidArgument};
  Telemetry telemetry{};
  std::uint8_t attempts{};
};

// Performs a bounded read-only FC03 poll over a caller-provided byte exchange.
// The caller owns the UART/isolator implementation and must enforce timeout_ms.
// Only timeouts and corrupt/malformed frames are retried; model/address/function
// errors and disconnected transports return immediately. This never writes.
ReadResult ReadStatusRegisters(std::uint8_t address, std::uint32_t timeout_ms,
                               std::uint8_t max_attempts,
                               ExchangeFunction exchange, void* context);

}  // namespace smartbenchpsu::dps5005
