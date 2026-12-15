#include "smartbenchpsu/api_route_policy.hpp"

#include <iostream>

using namespace smartbenchpsu::api;

#define CHECK(condition)                                                       \
  do {                                                                         \
    if (!(condition)) {                                                        \
      std::cerr << "CHECK failed at line " << __LINE__ << ": " #condition     \
                << std::endl;                                                  \
      return 1;                                                                \
    }                                                                          \
  } while (false)

namespace {
RequestContext Ready() { return {true, true, true, true, true, 1U}; }
}

int main() {
  SessionGate gate;
  constexpr auto events = "/api/v1/events";
  const auto request = [&](RequestStamp stamp) {
    return evaluate_session_request(gate, stamp, Method::Get, events, Ready());
  };
  CHECK(!request({1, 1, 10}).event_stream);
  CHECK(!gate.open({}, 1, 10, 20));
  CHECK(!gate.open(Ready(), 1, 10, 10));
  CHECK(gate.open(Ready(), 1, 10, 20));
  CHECK(request({1, 0, 10}).decision == Decision::DenyReplay);
  CHECK(request({1, 1, 10}).event_stream);
  CHECK(!request({1, 1, 11}).event_stream);
  CHECK(!gate.allow_event({}, 1, 12));
  CHECK(gate.allow_event(Ready(), 1, 19));
  CHECK(!gate.allow_event(Ready(), 1, 20));
  CHECK(!request({1, 2, 19}).event_stream);
  CHECK(!gate.open(Ready(), 1, 21, 30));
  CHECK(gate.open(Ready(), 2, 21, 30));
  CHECK(!request({1, 3, 22}).event_stream);
  CHECK(request({2, 1, 23}).event_stream);
  CHECK(!request({2, 2, 22}).event_stream);
  CHECK(!request({2, 3, 24}).event_stream);
  CHECK(gate.open(Ready(), 3, 25, 30));
  gate.revoke();
  CHECK(!gate.allow_event(Ready(), 3, 26));

  auto result = evaluate_request(Method::Get, "/api/v1/telemetry", Ready());
  CHECK(result.route == Route::Telemetry);
  CHECK(result.decision == Decision::AllowReadOnly);
  CHECK(result.read_only && !result.event_stream);

  result = evaluate_request(Method::Get, "/api/v1/events", Ready());
  CHECK(result.route == Route::Events);
  CHECK(result.event_stream && result.read_only);
  CHECK(result.decision == Decision::AllowReadOnly);

  result = evaluate_request(Method::Post, "/api/v1/runtime/setpoints", Ready());
  CHECK(result.route == Route::Setpoints);
  CHECK(result.decision == Decision::RouteThroughDeviceRuntime);
  CHECK(!result.read_only);

  result = evaluate_request(Method::Post, "/api/v1/runtime/output/enable",
                            Ready());
  CHECK(result.route == Route::EnableOutput);
  CHECK(result.decision == Decision::RouteThroughDeviceRuntime);
  result = evaluate_request(Method::Post, "/api/v1/runtime/output/disable",
                            Ready());
  CHECK(result.route == Route::DisableOutput);
  CHECK(result.decision == Decision::RouteThroughDeviceRuntime);
  result = evaluate_request(Method::Post,
                            "/api/v1/runtime/fault/acknowledge", Ready());
  CHECK(result.route == Route::AcknowledgeFault);
  CHECK(result.decision == Decision::RouteThroughDeviceRuntime);

  result = evaluate_request(Method::Post, "/api/v1/telemetry", Ready());
  CHECK(result.route == Route::Unknown);
  CHECK(result.decision == Decision::DenyUnknownCommand);
  result = evaluate_request(Method::Get, "/api/v1/telemetry?all=true", Ready());
  CHECK(result.route == Route::Unknown);
  result = evaluate_request(Method::Other, "/api/v1/runtime/output/enable",
                            Ready());
  CHECK(result.route == Route::Unknown);
  result = evaluate_request(Method::Post, "/api/v1/runtime/output/enable",
                            RequestContext{});
  CHECK(result.decision == Decision::DenyUnauthenticated);

  std::cout << "API route policy checks PASS" << std::endl;
  return 0;
}
