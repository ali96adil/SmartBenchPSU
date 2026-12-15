#include "smartbenchpsu/runtime_history.hpp"

#include <cstdint>
#include <iostream>
#include <limits>

using namespace smartbenchpsu;
using namespace smartbenchpsu::runtime;

#define CHECK(condition)                                                       \
  do {                                                                         \
    if (!(condition)) {                                                        \
      std::cerr << "CHECK failed at line " << __LINE__ << ": " #condition     \
                << std::endl;                                                  \
      return 1;                                                                \
    }                                                                          \
  } while (false)

int main() {
  RuntimeHistory history;
  CHECK(history.measurement_count() == 0U);
  CHECK(history.fault_event_count() == 0U);
  CHECK(!history.append_measurement(
      {std::numeric_limits<float>::quiet_NaN(), 0.1F, 25.0F, 10U, 1U}));
  CHECK(!history.append_measurement({1.0F, -0.1F, 25.0F, 10U, 1U}));

  for (std::uint64_t sequence = 1U; sequence <= 20U; ++sequence) {
    CHECK(history.append_measurement(
        {1.0F, 0.1F, 25.0F, sequence * 10U, sequence}));
    CHECK(history.append_fault_event({FaultEventKind::Latched,
                                      SafetyFault::CommunicationLost,
                                      sequence * 10U, sequence}));
  }

  CHECK(history.measurement_count() == kTelemetryHistoryCapacity);
  CHECK(history.fault_event_count() == kFaultHistoryCapacity);

  Measurement first_sample{};
  Measurement last_sample{};
  CHECK(history.measurement_at(0U, &first_sample));
  CHECK(history.measurement_at(kTelemetryHistoryCapacity - 1U, &last_sample));
  CHECK(first_sample.sequence == 5U);
  CHECK(last_sample.sequence == 20U);
  CHECK(!history.measurement_at(kTelemetryHistoryCapacity, &last_sample));
  CHECK(!history.measurement_at(0U, nullptr));

  FaultEvent first_fault{};
  FaultEvent last_fault{};
  CHECK(history.fault_event_at(0U, &first_fault));
  CHECK(history.fault_event_at(kFaultHistoryCapacity - 1U, &last_fault));
  CHECK(first_fault.sample_sequence == 5U);
  CHECK(last_fault.sample_sequence == 20U);

  const auto exported = history.snapshot();
  CHECK(exported.measurement_count == kTelemetryHistoryCapacity);
  CHECK(exported.fault_event_count == kFaultHistoryCapacity);
  CHECK(exported.measurements[0U].sequence == 5U);
  CHECK(exported.fault_events[kFaultHistoryCapacity - 1U].sample_sequence ==
        20U);

  CHECK(!history.append_fault_event(
      {FaultEventKind::Latched, SafetyFault::None, 210U, 21U}));
  CHECK(!history.append_fault_event(
      {static_cast<FaultEventKind>(255U), SafetyFault::None, 220U, 22U}));
  CHECK(history.append_fault_event(
      {FaultEventKind::WatchdogReset, SafetyFault::None, 230U, 0U}));
  CHECK(history.fault_event_count() == kFaultHistoryCapacity);
  CHECK(history.fault_event_at(kFaultHistoryCapacity - 1U, &last_fault));
  CHECK(last_fault.kind == FaultEventKind::WatchdogReset);
  CHECK(last_fault.fault == SafetyFault::None);

  std::cout << "Runtime history bounds checks PASS" << std::endl;
  return 0;
}
