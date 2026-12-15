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

BootResult DeviceRuntime::boot(StartupChecks checks, std::uint64_t now_ms) {
  if (booted_) {
    return BootResult::AlreadyBooted;
  }
  booted_ = true;
  safety_.startup(checks.self_test_passed, checks.interlock_closed,
                  checks.communication_healthy);
  record_fault_transition(now_ms);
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
  if (accepted) {
    history_.append_measurement(measurement);
  }
  record_fault_transition(now_ms, measurement.sequence);
  poll(now_ms);
  return accepted;
}

bool DeviceRuntime::request_enable(std::uint64_t now_ms) {
  return booted_ && configuration_valid_ && output_control_capable_ &&
         safety_.enable(now_ms);
}

void DeviceRuntime::poll(std::uint64_t now_ms) {
  if (booted_) {
    safety_.poll(now_ms);
    if (deadline_) {
      if (!safety_.output_requested() || now_ms < last_timed_poll_ || now_ms >= deadline_)
        request_disable();
      else
        last_timed_poll_ = now_ms;
    }
    record_fault_transition(now_ms);
  }
}

void DeviceRuntime::reject_sample(SafetyFault reason, std::uint64_t now_ms) {
  if (!booted_) return;
  safety_.reject_sample(reason, now_ms);
  record_fault_transition(now_ms);
}

bool DeviceRuntime::request_timed_enable(std::uint64_t now, std::uint64_t duration) {
  if (!duration || duration > 14400000 || duration > UINT64_MAX - now ||
      deadline_ || safety_.output_requested() || !request_enable(now)) return false;
  last_timed_poll_ = now;
  deadline_ = now + duration;
  return true;
}

void DeviceRuntime::request_disable() {
  deadline_ = 0;
  safety_.disable();
}

void DeviceRuntime::interlock(bool closed, std::uint64_t now_ms) {
  if (booted_) {
    safety_.interlock(closed, now_ms);
    record_fault_transition(now_ms);
  }
}

void DeviceRuntime::communication(bool healthy, std::uint64_t now_ms) {
  if (booted_) {
    safety_.communication(healthy, now_ms);
    record_fault_transition(now_ms);
  }
}

bool DeviceRuntime::acknowledge_fault(std::uint64_t now_ms) {
  if (!booted_ || !configuration_valid_ ||
      !safety_.clear_fault(true, now_ms)) {
    return false;
  }
  history_.append_fault_event({FaultEventKind::Acknowledged, recorded_fault_,
                               now_ms, 0U, now_ms != 0U});
  fault_latched_recorded_ = false;
  recorded_fault_ = SafetyFault::None;
  return true;
}

void DeviceRuntime::watchdog_reset(std::uint64_t now_ms) {
  history_.append_fault_event({FaultEventKind::WatchdogReset,
                               safety_.fault(), now_ms, 0U, now_ms != 0U});
  deadline_ = 0;
  safety_.watchdog_reset();
  booted_ = false;
  fault_latched_recorded_ = false;
  recorded_fault_ = SafetyFault::None;
}

void DeviceRuntime::record_fault_transition(std::uint64_t now_ms,
                                            std::uint64_t sample_sequence) {
  if (!safety_.output_requested()) deadline_ = 0;
  if (safety_.state() != SafetyState::FaultLatched ||
      safety_.fault() == SafetyFault::None ||
      (fault_latched_recorded_ && recorded_fault_ == safety_.fault())) {
    return;
  }
  history_.append_fault_event({FaultEventKind::Latched, safety_.fault(),
                               now_ms, sample_sequence, now_ms != 0U});
  fault_latched_recorded_ = true;
  recorded_fault_ = safety_.fault();
}

Snapshot DeviceRuntime::snapshot() const {
  return {safety_.state(), safety_.fault(), configuration_valid_,
          hardware_profile_qualified_, output_control_capable_, booted_,
          safety_.output_requested()};
}

}  // namespace smartbenchpsu::runtime
