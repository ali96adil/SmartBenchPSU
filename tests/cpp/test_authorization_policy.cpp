#include "smartbenchpsu/authorization_policy.hpp"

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
RequestContext Ready() { return {true, true, true, true, true, 0U}; }
}

int main() {
  RequestContext context{};
  CHECK(authorize(context, Command::ReadTelemetry) ==
        Decision::DenyUnauthenticated);

  context = Ready();
  CHECK(authorize(context, Command::ReadTelemetry) == Decision::AllowReadOnly);
  CHECK(authorize(context, Command::ChangeSetpoints) ==
        Decision::RouteThroughDeviceRuntime);
  CHECK(authorize(context, Command::EnableOutput) ==
        Decision::RouteThroughDeviceRuntime);
  CHECK(authorize(context, Command::DisableOutput) ==
        Decision::RouteThroughDeviceRuntime);
  CHECK(authorize(context, Command::AcknowledgeFault) ==
        Decision::RouteThroughDeviceRuntime);

  context.session_active = false;
  CHECK(authorize(context, Command::EnableOutput) ==
        Decision::DenyUnauthenticated);
  context = Ready();
  context.authenticated = false;
  CHECK(authorize(context, Command::ReadTelemetry) ==
        Decision::DenyUnauthenticated);
  context = Ready();
  context.secure_transport = false;
  CHECK(authorize(context, Command::ChangeSetpoints) ==
        Decision::DenyInsecureTransport);
  context = Ready();
  context.per_device_identity_verified = false;
  CHECK(authorize(context, Command::ReadTelemetry) ==
        Decision::DenyUnverifiedDeviceIdentity);
  context = Ready();
  context.required_scope_granted = false;
  CHECK(authorize(context, Command::EnableOutput) ==
        Decision::DenyMissingScope);
  context = Ready();
  context.body_bytes = kMaxRequestBodyBytes + 1U;
  CHECK(authorize(context, Command::ReadTelemetry) ==
        Decision::DenyOversizedRequest);
  context = Ready();
  CHECK(authorize(context, static_cast<Command>(255U)) ==
        Decision::DenyUnknownCommand);

  std::cout << "API authorization policy checks PASS" << std::endl;
  return 0;
}
