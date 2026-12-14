#include "smartbenchpsu/authorization_policy.hpp"

namespace smartbenchpsu::api {

Decision authorize(const RequestContext& context, Command command) {
  if (!context.session_active || !context.authenticated) {
    return Decision::DenyUnauthenticated;
  }
  if (!context.secure_transport) {
    return Decision::DenyInsecureTransport;
  }
  if (!context.per_device_identity_verified) {
    return Decision::DenyUnverifiedDeviceIdentity;
  }
  if (!context.required_scope_granted) {
    return Decision::DenyMissingScope;
  }
  if (context.body_bytes > kMaxRequestBodyBytes) {
    return Decision::DenyOversizedRequest;
  }

  switch (command) {
    case Command::ReadTelemetry:
      return Decision::AllowReadOnly;
    case Command::ChangeSetpoints:
    case Command::EnableOutput:
    case Command::DisableOutput:
    case Command::AcknowledgeFault:
      return Decision::RouteThroughDeviceRuntime;
  }
  return Decision::DenyUnknownCommand;
}

bool SessionGate::open(const RequestContext& context, std::uint64_t generation,
                       std::uint64_t now_ms, std::uint64_t expires_ms) {
  revoke();
  if (generation <= generation_ || now_ms < last_ms_ || expires_ms <= now_ms ||
      authorize(context, Command::ReadTelemetry) != Decision::AllowReadOnly) {
    return false;
  }
  generation_ = generation;
  last_ms_ = now_ms;
  expires_ms_ = expires_ms;
  sequence_ = 0;
  active_ = true;
  return true;
}

bool SessionGate::live(std::uint64_t generation, std::uint64_t now_ms) {
  if (!active_ || generation != generation_) return false;
  if (now_ms < last_ms_ || now_ms >= expires_ms_) {
    revoke();
    return false;
  }
  last_ms_ = now_ms;
  return true;
}

Decision SessionGate::check(Decision authorized, RequestStamp stamp) {
  if (!live(stamp.generation, stamp.now_ms)) return Decision::DenyUnauthenticated;
  if (authorized != Decision::AllowReadOnly &&
      authorized != Decision::RouteThroughDeviceRuntime) return authorized;
  if (stamp.sequence <= sequence_) return Decision::DenyReplay;
  sequence_ = stamp.sequence;
  return authorized;
}

bool SessionGate::allow_event(const RequestContext& context,
                              std::uint64_t generation, std::uint64_t now_ms) {
  return live(generation, now_ms) &&
         authorize(context, Command::ReadTelemetry) == Decision::AllowReadOnly;
}

}  // namespace smartbenchpsu::api
