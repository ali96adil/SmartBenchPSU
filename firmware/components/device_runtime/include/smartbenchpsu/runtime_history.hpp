#pragma once

#include "smartbenchpsu/safety_core.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

namespace smartbenchpsu::runtime {

constexpr std::size_t kTelemetryHistoryCapacity = 16;
constexpr std::size_t kFaultHistoryCapacity = 16;

enum class FaultEventKind : std::uint8_t {
  Latched,
  Acknowledged,
  WatchdogReset,
};

// Fixed-size, numeric-only records. Credentials, network identifiers, command
// text and other free-form strings are deliberately not representable here.
struct FaultEvent {
  FaultEventKind kind{FaultEventKind::Latched};
  SafetyFault fault{SafetyFault::None};
  std::uint64_t timestamp_ms{0};
  std::uint64_t sample_sequence{0};
  bool timestamp_valid{false};
};

struct RuntimeHistorySnapshot {
  std::array<Measurement, kTelemetryHistoryCapacity> measurements{};
  std::array<FaultEvent, kFaultHistoryCapacity> fault_events{};
  std::size_t measurement_count{0};
  std::size_t fault_event_count{0};
};

class RuntimeHistory final {
 public:
  bool append_measurement(const Measurement& measurement);
  bool append_fault_event(const FaultEvent& event);

  std::size_t measurement_count() const { return measurement_count_; }
  std::size_t fault_event_count() const { return fault_event_count_; }
  bool measurement_at(std::size_t oldest_first_index,
                     Measurement* measurement) const;
  bool fault_event_at(std::size_t oldest_first_index,
                      FaultEvent* event) const;
  RuntimeHistorySnapshot snapshot() const;

 private:
  std::array<Measurement, kTelemetryHistoryCapacity> measurements_{};
  std::array<FaultEvent, kFaultHistoryCapacity> fault_events_{};
  std::size_t measurement_next_{0};
  std::size_t measurement_count_{0};
  std::size_t fault_event_next_{0};
  std::size_t fault_event_count_{0};
};

}  // namespace smartbenchpsu::runtime
