#include "smartbenchpsu/safety_core.hpp"

#include <cmath>
#include <stdexcept>

namespace smartbenchpsu {

SafetyCore::SafetyCore(SafetyLimits limits) : limits_(limits) {
  configuration_valid_ =
      std::isfinite(limits_.max_voltage_v) && limits_.max_voltage_v > 0.0F &&
      std::isfinite(limits_.max_current_a) && limits_.max_current_a > 0.0F &&
      std::isfinite(limits_.max_power_w) && limits_.max_power_w > 0.0F &&
      std::isfinite(limits_.max_temperature_c) &&
      limits_.max_temperature_c > 0.0F &&
      limits_.max_measurement_age_ms > 0;
  if (!configuration_valid_) {
    trip(SafetyFault::InvalidConfiguration);
  }
}

void SafetyCore::startup(bool self_test_passed, bool interlock_closed,
                         bool communication_healthy) {
  // Only a reset opens another startup epoch.
  if (state_ != SafetyState::BootSafe) {
    trip(SafetyFault::SelfTestFailed);
    return;
  }
  has_measurement_ = false;
  output_requested_ = false;
  self_test_passed_ = self_test_passed;
  interlock_closed_ = interlock_closed;
  communication_healthy_ = communication_healthy;
  if (!configuration_valid_) {
    trip(SafetyFault::InvalidConfiguration);
  } else if (!self_test_passed) {
    trip(SafetyFault::SelfTestFailed);
  } else if (!interlock_closed_) {
    trip(SafetyFault::InterlockOpen);
  } else if (!communication_healthy_) {
    trip(SafetyFault::CommunicationLost);
  } else {
    state_ = SafetyState::Ready;
  }
}

void SafetyCore::watchdog_reset() {
  output_requested_ = false;
  state_ = SafetyState::BootSafe;
  fault_ = SafetyFault::None;
  setpoints_ = {};
  has_measurement_ = false;
  recovery_ms_ = 0;
  has_sequence_ = false;
  last_sequence_ = 0;
  interlock_closed_ = false;
  communication_healthy_ = false;
  self_test_passed_ = false;
  if (!configuration_valid_) {
    trip(SafetyFault::InvalidConfiguration);
  }
}

bool SafetyCore::setpoints(float voltage_v, float current_a) {
  if (!configuration_valid_ || state_ != SafetyState::Ready ||
      !std::isfinite(voltage_v) ||
      !std::isfinite(current_a) || voltage_v < 0.0F || current_a < 0.0F ||
      voltage_v > limits_.max_voltage_v || current_a > limits_.max_current_a ||
      voltage_v * current_a > limits_.max_power_w) {
    return false;
  }
  setpoints_ = {voltage_v, current_a};
  return true;
}

bool SafetyCore::observe(const Measurement& measurement, std::uint64_t now_ms) {
  if (!configuration_valid_) {
    trip(SafetyFault::InvalidConfiguration);
    return false;
  }
  // Check the previous deadline before replacing the sample. A late
  // arrival between supervisor ticks cannot conceal an expired stream.
  if (output_requested_ && !measurement_fresh(now_ms)) {
    trip(SafetyFault::StaleTelemetry);
    return false;
  }
  if (!std::isfinite(measurement.voltage_v) ||
      !std::isfinite(measurement.current_a) ||
      !std::isfinite(measurement.temperature_c) || measurement.voltage_v < 0.0F ||
      measurement.current_a < 0.0F || measurement.captured_at_ms > now_ms ||
      (has_sequence_ && measurement.sequence <= last_sequence_)) {
    trip(SafetyFault::InvalidMeasurement);
    return false;
  }
  if (now_ms - measurement.captured_at_ms > limits_.max_measurement_age_ms) {
    trip(SafetyFault::StaleTelemetry);
    return false;
  }
  if (measurement.captured_at_ms < recovery_ms_ ||
      (has_sequence_ && measurement.captured_at_ms < measurement_.captured_at_ms)) {
    trip(SafetyFault::InvalidMeasurement);
    return false;
  }
  if (measurement.voltage_v > limits_.max_voltage_v) {
    trip(SafetyFault::OverVoltage);
    return false;
  }
  if (measurement.current_a > limits_.max_current_a) {
    trip(SafetyFault::OverCurrent);
    return false;
  }
  if (measurement.voltage_v * measurement.current_a > limits_.max_power_w) {
    trip(SafetyFault::OverPower);
    return false;
  }
  if (measurement.temperature_c > limits_.max_temperature_c) {
    trip(SafetyFault::OverTemperature);
    return false;
  }
  measurement_ = measurement;
  has_measurement_ = true;
  has_sequence_ = true;
  last_sequence_ = measurement.sequence;
  return true;
}

bool SafetyCore::enable(std::uint64_t now_ms) {
  if (!configuration_valid_ || state_ != SafetyState::Ready ||
      !interlock_closed_ ||
      !communication_healthy_ || !measurement_fresh(now_ms) ||
      setpoints_.voltage_v <= 0.0F || setpoints_.current_a <= 0.0F) {
    return false;
  }
  output_requested_ = true;
  state_ = SafetyState::OutputEnabled;
  return true;
}

void SafetyCore::poll(std::uint64_t now_ms) {
  if (state_ == SafetyState::OutputEnabled && !measurement_fresh(now_ms)) {
    trip(SafetyFault::StaleTelemetry);
  }
}

void SafetyCore::reject_sample(SafetyFault reason, std::uint64_t now_ms) {
  if (now_ms > recovery_ms_) recovery_ms_ = now_ms;
  switch (reason) {
    case SafetyFault::InvalidConfiguration:
    case SafetyFault::OverVoltage:
    case SafetyFault::OverCurrent:
    case SafetyFault::OverPower:
    case SafetyFault::OverTemperature:
    case SafetyFault::CoolingFailed:
    case SafetyFault::OutputMismatch:
    case SafetyFault::StaleTelemetry:
      trip(reason);
      break;
    default: trip(SafetyFault::InvalidMeasurement);
  }
}

void SafetyCore::disable() {
  output_requested_ = false;
  if (state_ != SafetyState::FaultLatched && state_ != SafetyState::BootSafe) {
    state_ = SafetyState::Ready;
  }
}

void SafetyCore::interlock(bool closed, std::uint64_t now_ms) {
  if (closed && !interlock_closed_) {
    has_measurement_ = false;
    if (now_ms > recovery_ms_) {
      recovery_ms_ = now_ms;
    }
  }
  interlock_closed_ = closed;
  if (!closed) {
    trip(SafetyFault::InterlockOpen);
  }
}

void SafetyCore::communication(bool healthy, std::uint64_t now_ms) {
  if (healthy && !communication_healthy_) {
    has_measurement_ = false;
    if (now_ms > recovery_ms_) {
      recovery_ms_ = now_ms;
    }
  }
  communication_healthy_ = healthy;
  if (!healthy) {
    trip(SafetyFault::CommunicationLost);
  }
}

bool SafetyCore::clear_fault(bool explicit_acknowledgement,
                             std::uint64_t now_ms) {
  if (!configuration_valid_ || !explicit_acknowledgement ||
      state_ != SafetyState::FaultLatched ||
      output_requested_ || !self_test_passed_ || !interlock_closed_ ||
      !communication_healthy_ ||
      !measurement_fresh(now_ms) ||
      measurement_.temperature_c > limits_.max_temperature_c) {
    return false;
  }
  fault_ = SafetyFault::None;
  state_ = SafetyState::Ready;
  return true;
}

bool SafetyCore::measurement_fresh(std::uint64_t now_ms) const {
  return has_measurement_ && measurement_.captured_at_ms <= now_ms &&
         now_ms - measurement_.captured_at_ms <= limits_.max_measurement_age_ms;
}

void SafetyCore::trip(SafetyFault fault) {
  output_requested_ = false;
  has_measurement_ = false;
  if (state_ != SafetyState::FaultLatched) {
    fault_ = fault;
  }
  state_ = SafetyState::FaultLatched;
}

}  // namespace smartbenchpsu
