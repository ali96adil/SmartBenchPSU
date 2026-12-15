#pragma once

#include "smartbenchpsu/readback.hpp"

#include "smartbenchpsu/authorization_policy.hpp"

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
api::Decision authorize_command(const ParseResult& parsed,
                                const api::RequestContext& context);

api::Decision authorize_line(api::SessionGate& session, api::RequestStamp stamp,
                             std::string_view line, api::RequestContext context);

// A denied request produces no response bytes. A query with missing
// physical evidence returns UNAVAILABLE rather than a synthetic value.
struct Reply {
  char line[64]{};
};

Reply query(api::SessionGate& session, api::RequestStamp stamp,
            std::string_view line, api::RequestContext context,
            const readback::Reading& reading, std::uint64_t max_age_ms);

}  // namespace smartbenchpsu::scpi
