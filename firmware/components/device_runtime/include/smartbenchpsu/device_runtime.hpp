#pragma once

#include "smartbenchpsu/device_config.hpp"
#include "smartbenchpsu/hardware_profile.hpp"
#include "smartbenchpsu/runtime_history.hpp"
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

// Single-threaded coordinator for requests through SafetyCore. Callers must
// serialize access; this class provides no mutex or peripheral driver and makes
// no claim about physical output disconnection.
class DeviceRuntime final {
 public:
  explicit DeviceRuntime(
      const config::DeviceConfig& configuration,
      const config::HardwareProfile& profile = config::HardwareProfile{});

  BootResult boot(StartupChecks checks = {}, std::uint64_t now_ms = 0U);
  bool setpoints(float voltage_v, float current_a);
  Setpoints requested_setpoints() const { return safety_.requested_setpoints(); }
  bool observe(const Measurement& measurement, std::uint64_t now_ms);
  // The serialized owner must call periodically using the measurement clock,
  // even when no telemetry arrives. This is not a physical disconnect.
  void poll(std::uint64_t now_ms);
  bool request_enable(std::uint64_t now_ms);
  // Local one-shot timer. Network peers cannot reset a running deadline.
  bool request_timed_enable(std::uint64_t now_ms, std::uint64_t duration_ms);
  void request_disable();
  void reject_sample(SafetyFault reason, std::uint64_t now_ms);
  void interlock(bool closed, std::uint64_t now_ms = 0U);
  void communication(bool healthy, std::uint64_t now_ms = 0U);
  bool acknowledge_fault(std::uint64_t now_ms);
  void watchdog_reset(std::uint64_t now_ms = 0U);
  Snapshot snapshot() const;
  const RuntimeHistory& history() const { return history_; }

 private:
  std::uint64_t deadline_{}, last_timed_poll_{};
  bool configuration_valid_{false};
  bool hardware_profile_qualified_{false};
  bool output_control_capable_{false};
  bool booted_{false};
  bool fault_latched_recorded_{false};
  SafetyFault recorded_fault_{SafetyFault::None};
  RuntimeHistory history_{};
  SafetyCore safety_;

  void record_fault_transition(std::uint64_t now_ms,
                              std::uint64_t sample_sequence = 0U);
};

}  // namespace smartbenchpsu::runtime
