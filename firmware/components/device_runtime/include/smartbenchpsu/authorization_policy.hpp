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
  DenyReplay,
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

// Single owner, one authenticated connection. Generation is assigned by the
// server and bound to a verified channel, never used as a bearer credential.
struct RequestStamp {
  std::uint64_t generation;
  std::uint64_t sequence;
  std::uint64_t now_ms;  // owner clock, never supplied by the peer
};

class SessionGate final {
 public:
  SessionGate() = default;
  SessionGate(const SessionGate&) = delete;
  SessionGate& operator=(const SessionGate&) = delete;
  bool open(const RequestContext& context, std::uint64_t generation,
            std::uint64_t now_ms, std::uint64_t expires_ms);
  void revoke() { active_ = false; }
  Decision check(Decision authorized, RequestStamp stamp);
  bool allow_event(const RequestContext& context, std::uint64_t generation,
                   std::uint64_t now_ms);

 private:
  bool live(std::uint64_t generation, std::uint64_t now_ms);
  bool active_{false};
  std::uint64_t generation_{0};
  std::uint64_t last_ms_{0};
  std::uint64_t expires_ms_{0};
  std::uint64_t sequence_{0};
};

}  // namespace smartbenchpsu::api
