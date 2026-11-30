#include "smartbenchpsu/device_runtime.hpp"

namespace smartbenchpsu::runtime {

DeviceRuntime::DeviceRuntime(const config::DeviceConfig& configuration,
                             const config::HardwareProfile& profile)
    : configuration_valid_(config::valid(configuration)),
      hardware_profile_qualified_(
          config::valid(profile) && profile.qualification ==
                                       config::ProfileQualification::PhysicallyQualified),
      output_control_capable_(config::can_control_output(profile)),
      safety_(configuration_valid_ ? configuration.limits : SafetyLimits{}) {}

BootResult DeviceRuntime::boot(StartupChecks checks) {
  if (booted_) {
    return BootResult::AlreadyBooted;
  }
  booted_ = true;
  safety_.startup(checks.self_test_passed, checks.interlock_closed,
                  checks.communication_healthy);
  return safety_.state() == SafetyState::Ready ? BootResult::StartedReady
                                               : BootResult::StartedFaultLatched;
}

bool DeviceRuntime::setpoints(float voltage_v, float current_a) {
  return booted_ && configuration_valid_ &&
         safety_.setpoints(voltage_v, current_a);
}

bool DeviceRuntime::observe(const Measurement& measurement,
                            std::uint64_t now_ms) {
  if (!booted_ || !configuration_valid_) {
    return false;
  }
  const bool accepted = safety_.observe(measurement, now_ms);
  safety_.poll(now_ms);
  return accepted;
}

bool DeviceRuntime::request_enable(std::uint64_t now_ms) {
  return booted_ && configuration_valid_ && output_control_capable_ &&
         safety_.enable(now_ms);
}

void DeviceRuntime::request_disable() {
  safety_.disable();
}

void DeviceRuntime::interlock(bool closed) {
  if (booted_) {
    safety_.interlock(closed);
  }
}

void DeviceRuntime::communication(bool healthy) {
  if (booted_) {
    safety_.communication(healthy);
  }
}

bool DeviceRuntime::acknowledge_fault(std::uint64_t now_ms) {
  return booted_ && configuration_valid_ &&
         safety_.clear_fault(true, now_ms);
}

void DeviceRuntime::watchdog_reset() {
  safety_.watchdog_reset();
  booted_ = false;
}

Snapshot DeviceRuntime::snapshot() const {
  return {safety_.state(), safety_.fault(), configuration_valid_,
          hardware_profile_qualified_, output_control_capable_, booted_,
          safety_.output_requested()};
}

}  // namespace smartbenchpsu::runtime
