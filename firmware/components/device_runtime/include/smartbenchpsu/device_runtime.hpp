#pragma once

#include "smartbenchpsu/device_config.hpp"
#include "smartbenchpsu/hardware_profile.hpp"
#include "smartbenchpsu/safety_core.hpp"

namespace smartbenchpsu::runtime {

struct StartupChecks {
  bool self_test_passed{false};
  bool interlock_closed{false};
  bool communication_healthy{false};
};

struct Snapshot {
  SafetyState state{SafetyState::BootSafe};
  SafetyFault fault{SafetyFault::None};
  bool configuration_valid{false};
  bool hardware_profile_qualified{false};
  bool output_control_capable{false};
  bool booted{false};
  bool output_requested{false};
};

enum class BootResult : std::uint8_t {
  StartedReady,
  StartedFaultLatched,
  AlreadyBooted,
};

// Serializes all software requests through SafetyCore. It owns no peripheral
// driver and makes no claim about physical output disconnection.
class DeviceRuntime final {
 public:
  explicit DeviceRuntime(
      const config::DeviceConfig& configuration,
      const config::HardwareProfile& profile = config::HardwareProfile{});

  BootResult boot(StartupChecks checks = {});
  bool setpoints(float voltage_v, float current_a);
  bool observe(const Measurement& measurement, std::uint64_t now_ms);
  bool request_enable(std::uint64_t now_ms);
  void request_disable();
  void interlock(bool closed);
  void communication(bool healthy);
  bool acknowledge_fault(std::uint64_t now_ms);
  void watchdog_reset();
  Snapshot snapshot() const;

 private:
  bool configuration_valid_{false};
  bool hardware_profile_qualified_{false};
  bool output_control_capable_{false};
  bool booted_{false};
  SafetyCore safety_;
};

}  // namespace smartbenchpsu::runtime
