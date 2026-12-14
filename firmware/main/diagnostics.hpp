#pragma once

#include "smartbenchpsu/device_runtime.hpp"
#include "smartbenchpsu/network_owner.hpp"

#include <string_view>

namespace smartbenchpsu::diagnostics {

struct Asset {
  std::string_view mime;
  std::string_view bytes;
};

// Exact paths only. Future HTTP integration must authenticate before lookup.
Asset lookup(std::string_view path);

// The development image can attest only to a locked software state.
inline std::string_view locked_status(runtime::Snapshot snapshot, network::Status status) {
  if (!snapshot.booted || snapshot.output_control_capable || snapshot.output_requested ||
      snapshot.state != SafetyState::FaultLatched || status.phase != network::Phase::Offline)
    return {};
  return R"({"schema":1,"source":"development","simulation_only":false,"network":"offline","control_locked":true,"physical_output":null,"telemetry":null})";
}

}  // namespace smartbenchpsu::diagnostics
