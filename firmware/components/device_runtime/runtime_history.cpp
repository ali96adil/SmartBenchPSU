#include "smartbenchpsu/runtime_history.hpp"

#include <cmath>

namespace smartbenchpsu::runtime {
namespace {

bool valid_fault(SafetyFault fault) {
  return static_cast<std::uint8_t>(fault) <=
         static_cast<std::uint8_t>(SafetyFault::OverTemperature);
}

bool valid_kind(FaultEventKind kind) {
  return static_cast<std::uint8_t>(kind) <=
         static_cast<std::uint8_t>(FaultEventKind::WatchdogReset);
}

}  // namespace

bool RuntimeHistory::append_measurement(const Measurement& measurement) {
  if (!std::isfinite(measurement.voltage_v) ||
      !std::isfinite(measurement.current_a) ||
      !std::isfinite(measurement.temperature_c) || measurement.voltage_v < 0.0F ||
      measurement.current_a < 0.0F) {
    return false;
  }
  measurements_[measurement_next_] = measurement;
  measurement_next_ = (measurement_next_ + 1U) % measurements_.size();
  if (measurement_count_ < measurements_.size()) {
    ++measurement_count_;
  }
  return true;
}

bool RuntimeHistory::append_fault_event(const FaultEvent& event) {
  if (!valid_kind(event.kind) || !valid_fault(event.fault) ||
      (event.kind != FaultEventKind::WatchdogReset &&
       event.fault == SafetyFault::None)) {
    return false;
  }
  fault_events_[fault_event_next_] = event;
  fault_event_next_ = (fault_event_next_ + 1U) % fault_events_.size();
  if (fault_event_count_ < fault_events_.size()) {
    ++fault_event_count_;
  }
  return true;
}

bool RuntimeHistory::measurement_at(std::size_t oldest_first_index,
                                    Measurement* measurement) const {
  if (measurement == nullptr || oldest_first_index >= measurement_count_) {
    return false;
  }
  const std::size_t oldest =
      (measurement_next_ + measurements_.size() - measurement_count_) %
      measurements_.size();
  *measurement = measurements_[(oldest + oldest_first_index) %
                                measurements_.size()];
  return true;
}

bool RuntimeHistory::fault_event_at(std::size_t oldest_first_index,
                                   FaultEvent* event) const {
  if (event == nullptr || oldest_first_index >= fault_event_count_) {
    return false;
  }
  const std::size_t oldest =
      (fault_event_next_ + fault_events_.size() - fault_event_count_) %
      fault_events_.size();
  *event = fault_events_[(oldest + oldest_first_index) % fault_events_.size()];
  return true;
}

RuntimeHistorySnapshot RuntimeHistory::snapshot() const {
  RuntimeHistorySnapshot result{};
  result.measurement_count = measurement_count_;
  result.fault_event_count = fault_event_count_;
  for (std::size_t index = 0; index < measurement_count_; ++index) {
    measurement_at(index, &result.measurements[index]);
  }
  for (std::size_t index = 0; index < fault_event_count_; ++index) {
    fault_event_at(index, &result.fault_events[index]);
  }
  return result;
}

}  // namespace smartbenchpsu::runtime
