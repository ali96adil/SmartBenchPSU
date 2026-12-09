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

}  // namespace smartbenchpsu::api
