#pragma once

#include "smartbenchpsu/authorization_policy.hpp"

#include <string_view>

namespace smartbenchpsu::api {

enum class Method : std::uint8_t { Get, Post, Other };
enum class Route : std::uint8_t {
  Unknown,
  Telemetry,
  Events,
  Setpoints,
  EnableOutput,
  DisableOutput,
  AcknowledgeFault,
};

struct RequestResult {
  Route route{Route::Unknown};
  Command command{Command::ReadTelemetry};
  Decision decision{Decision::DenyUnknownCommand};
  bool event_stream{false};
  bool read_only{false};
};

// Exact-path, transport-neutral router. It accepts no query/alias routes,
// starts no server and never executes the returned command.
RequestResult evaluate_request(Method method, std::string_view path,
                               const RequestContext& context);

RequestResult evaluate_session_request(SessionGate& session, RequestStamp stamp,
                                       Method method, std::string_view path,
                                       const RequestContext& context);

}  // namespace smartbenchpsu::api
