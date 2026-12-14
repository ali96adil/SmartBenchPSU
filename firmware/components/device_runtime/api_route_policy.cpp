#include "smartbenchpsu/api_route_policy.hpp"

namespace smartbenchpsu::api {
namespace {

struct RouteEntry {
  Method method;
  std::string_view path;
  Route route;
  Command command;
  bool event_stream;
};

constexpr RouteEntry kRoutes[] = {
    {Method::Get, "/api/v1/telemetry", Route::Telemetry,
     Command::ReadTelemetry, false},
    {Method::Get, "/api/v1/events", Route::Events,
     Command::ReadTelemetry, true},
    {Method::Post, "/api/v1/runtime/setpoints", Route::Setpoints,
     Command::ChangeSetpoints, false},
    {Method::Post, "/api/v1/runtime/output/enable", Route::EnableOutput,
     Command::EnableOutput, false},
    {Method::Post, "/api/v1/runtime/output/disable", Route::DisableOutput,
     Command::DisableOutput, false},
    {Method::Post, "/api/v1/runtime/fault/acknowledge",
     Route::AcknowledgeFault, Command::AcknowledgeFault, false},
};

}  // namespace

RequestResult evaluate_request(Method method, std::string_view path,
                               const RequestContext& context) {
  for (const auto& entry : kRoutes) {
    if (entry.method == method && entry.path == path) {
      return {entry.route, entry.command, authorize(context, entry.command),
              entry.event_stream,
              entry.command == Command::ReadTelemetry};
    }
  }
  return {Route::Unknown, Command::ReadTelemetry, Decision::DenyUnknownCommand,
          false, false};
}

RequestResult evaluate_session_request(SessionGate& session, RequestStamp stamp,
                                       Method method, std::string_view path,
                                       const RequestContext& context) {
  auto result = evaluate_request(method, path, context);
  result.decision = session.check(result.decision, stamp);
  if (result.decision != Decision::AllowReadOnly &&
      result.decision != Decision::RouteThroughDeviceRuntime) {
    return {Route::Unknown, Command::ReadTelemetry, result.decision, false, false};
  }
  return result;
}

}  // namespace smartbenchpsu::api
