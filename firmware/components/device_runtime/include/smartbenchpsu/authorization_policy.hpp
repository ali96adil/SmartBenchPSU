#pragma once

#include <cstddef>
#include <cstdint>

namespace smartbenchpsu::api {

constexpr std::size_t kMaxRequestBodyBytes = 4096U;

enum class Command : std::uint8_t {
  ReadTelemetry,
  ChangeSetpoints,
  EnableOutput,
  DisableOutput,
  AcknowledgeFault,
};

enum class Decision : std::uint8_t {
  DenyUnauthenticated,
  DenyInsecureTransport,
  DenyUnverifiedDeviceIdentity,
  DenyMissingScope,
  DenyOversizedRequest,
  DenyUnknownCommand,
  AllowReadOnly,
  RouteThroughDeviceRuntime,
};

// Authorization facts only; no passwords, tokens, keys, or credentials are
// accepted or retained by this policy. This function authorizes routing only:
// it never executes a command or bypasses DeviceRuntime/SafetyCore.
struct RequestContext {
  bool session_active{false};
  bool authenticated{false};
  bool secure_transport{false};
  bool per_device_identity_verified{false};
  bool required_scope_granted{false};
  std::size_t body_bytes{0U};
};

Decision authorize(const RequestContext& context, Command command);

}  // namespace smartbenchpsu::api
