#pragma once

#include <cstddef>
#include <string_view>

namespace smartbenchpsu::scpi {

constexpr std::size_t kMaxLineBytes = 128U;

enum class Command {
  Identify,
  QueryVoltage,
  QueryCurrent,
  QueryOutput,
  QueryStatus,
  SetVoltage,
  SetCurrent,
  OutputOn,
  OutputOff,
};

enum class ParseError { None, Empty, TooLong, Invalid, Unsupported };

struct ParseResult {
  ParseError error{ParseError::Invalid};
  Command command{Command::QueryStatus};
  float value{0.0F};
};

ParseResult parse_line(std::string_view line);

}  // namespace smartbenchpsu::scpi
