#include "smartbenchpsu/status_queue.hpp"
#include "smartbenchpsu/device_runtime.hpp"

#include <cmath>
#include <cstdint>
#include <iostream>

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

namespace {

config::DeviceConfig TestConfig() {
  config::DeviceConfig value{};
  // Synthetic policy fixture only; these are not hardware ratings.
  value.limits = {5.0F, 2.0F, 10.0F, 65.0F, 100U};
  return value;
}

config::HardwareProfile TestProfile() {
  auto profile = config::HardwareProfile{};
  profile.qualification = config::ProfileQualification::PhysicallyQualified;
  profile.profile_id[0] = 'T';
  profile.board_revision[0] = 'R';
  profile.qualification_record[0] = 'D';
  profile.capabilities.physical_output_control = true;
  profile.isolation_verified = true;
  profile.independent_cutoff_verified = true;
  profile.independent_ovp_verified = true;
  profile.output_control_path_verified = true;
  return profile;
}

StartupChecks PassingChecks() { return {true, true, true}; }

Measurement SafeMeasurement(std::uint64_t sequence, std::uint64_t captured) {
  return {2.0F, 0.5F, 30.0F, captured, sequence};
}

}  // namespace

int main() {
  DeviceRuntime device{TestConfig(), TestProfile()};
  StatusQueue queue(device);
  const api::RequestContext verified{true, true, true, true, true, 0};
  CHECK(!queue.open(verified, 1, 0, 200));
  CHECK(device.boot(PassingChecks()) == BootResult::StartedReady);
  CHECK(device.setpoints(2, 0.5F));
  CHECK(device.observe(SafeMeasurement(1, 1), 1));
  CHECK(device.request_enable(1));
  CHECK(queue.open(verified, 1, 1, 200));
  for (std::uint64_t i = 1; i <= StatusQueue::kCapacity; ++i)
    CHECK(queue.enqueue(verified, {1, i, 1}));
  CHECK(!queue.enqueue(verified, {1, 9, 2}));
  queue.local_off();
  CHECK(!device.snapshot().output_requested);
  CHECK(!queue.take(verified, 99, 3));
  const auto first = queue.take(verified, 1, 3);
  CHECK(first && first->sequence == 1 && !first->policy.output_requested);
  CHECK(!queue.enqueue(verified, {1, 9, 3}));
  CHECK(queue.enqueue(verified, {1, 10, 3}));
  for (std::uint64_t i = 2; i <= 8; ++i) {
    const auto next = queue.take(verified, 1, 4);
    CHECK(next && next->sequence == i);
  }
  const auto wrapped = queue.take(verified, 1, 5);
  CHECK(wrapped && wrapped->sequence == 10);
  CHECK(!queue.take(verified, 1, 5));
  CHECK(queue.enqueue(verified, {1, 11, 6}));
  CHECK(queue.open(verified, 2, 7, 30));
  CHECK(!queue.take(verified, 2, 7));
  CHECK(!queue.enqueue(verified, {1, 12, 8}));
  CHECK(queue.enqueue(verified, {2, 1, 8}));
  CHECK(!queue.take(verified, 2, 30));
  CHECK(queue.open(verified, 3, 31, 90));
  CHECK(queue.enqueue(verified, {3, 1, 31}));
  CHECK(!queue.take({}, 3, 32));
  CHECK(!queue.enqueue(verified, {3, 2, 33}));
  CHECK(queue.open(verified, 4, 34, 100));
  CHECK(queue.enqueue(verified, {4, 1, 34}));
  CHECK(device.request_enable(34));
  queue.device_link_lost(35);
  CHECK(!device.snapshot().output_requested);
  CHECK(device.snapshot().fault == SafetyFault::CommunicationLost);
  CHECK(!queue.take(verified, 4, 36));
  CHECK(queue.open(verified, 5, 37, 100));
  CHECK(queue.enqueue(verified, {5, 1, 37}));
  queue.reset(38);
  CHECK(!queue.take(verified, 5, 39));
  CHECK(!device.snapshot().booted);
  CHECK(device.boot(PassingChecks()) == BootResult::StartedReady);
  CHECK(!queue.enqueue(verified, {5, 2, 40}));
  CHECK(!device.snapshot().output_requested);

  DeviceRuntime unconfigured(config::DeviceConfig{});
  CHECK(!unconfigured.snapshot().configuration_valid);
  CHECK(!unconfigured.setpoints(1.0F, 0.1F));
  CHECK(!unconfigured.request_enable(0U));
  CHECK(unconfigured.boot(PassingChecks()) == BootResult::StartedFaultLatched);
  CHECK(unconfigured.snapshot().fault == SafetyFault::InvalidConfiguration);
  CHECK(!unconfigured.setpoints(1.0F, 0.1F));
  CHECK(!unconfigured.request_enable(0U));
  CHECK(!unconfigured.snapshot().output_requested);

  DeviceRuntime incomplete_start{TestConfig()};
  CHECK(incomplete_start.boot() == BootResult::StartedFaultLatched);
  CHECK(incomplete_start.snapshot().fault == SafetyFault::SelfTestFailed);
  CHECK(!incomplete_start.request_enable(0U));
  CHECK(incomplete_start.boot(PassingChecks()) == BootResult::AlreadyBooted);

  DeviceRuntime runtime{TestConfig(), TestProfile()};
  CHECK(runtime.snapshot().state == SafetyState::BootSafe);
  CHECK(runtime.snapshot().hardware_profile_qualified);
  CHECK(runtime.snapshot().output_control_capable);
  CHECK(!runtime.request_enable(0U));
  CHECK(runtime.boot(PassingChecks()) == BootResult::StartedReady);
  CHECK(runtime.snapshot().state == SafetyState::Ready);
  CHECK(!runtime.request_enable(10U));
  CHECK(!runtime.setpoints(6.0F, 0.5F));
  CHECK(runtime.setpoints(2.0F, 0.5F));
  CHECK(runtime.observe(SafeMeasurement(1U, 10U), 10U));
  CHECK(runtime.request_enable(10U));
  CHECK(runtime.snapshot().output_requested);

  DeviceRuntime silence{TestConfig(), TestProfile()};
  silence.poll(500U);
  CHECK(!silence.snapshot().booted);
  CHECK(silence.boot(PassingChecks()) == BootResult::StartedReady);
  CHECK(silence.setpoints(2.0F, 0.5F));
  CHECK(silence.observe(SafeMeasurement(1U, 10U), 10U));
  CHECK(silence.request_enable(10U));
  silence.poll(110U);
  CHECK(silence.snapshot().output_requested);
  silence.poll(111U);
  CHECK(silence.snapshot().fault == SafetyFault::StaleTelemetry);
  CHECK(!silence.snapshot().output_requested);
  CHECK(silence.history().fault_event_count() == 1U);
  silence.poll(112U);
  CHECK(silence.history().fault_event_count() == 1U);
  CHECK(!silence.request_enable(112U));

  runtime.communication(false);
  CHECK(runtime.snapshot().state == SafetyState::FaultLatched);
  CHECK(!runtime.snapshot().output_requested);
  CHECK(runtime.history().fault_event_count() == 1U);
  auto latched_event = runtime::FaultEvent{};
  CHECK(runtime.history().fault_event_at(0U, &latched_event));
  CHECK(!latched_event.timestamp_valid);

  DeviceRuntime no_profile{TestConfig()};
  CHECK(no_profile.boot(PassingChecks()) == BootResult::StartedReady);
  CHECK(no_profile.setpoints(2.0F, 0.5F));
  CHECK(no_profile.observe(SafeMeasurement(1U, 1U), 1U));
  CHECK(!no_profile.snapshot().hardware_profile_qualified);
  CHECK(!no_profile.snapshot().output_control_capable);
  CHECK(!no_profile.request_enable(1U));
  CHECK(!no_profile.snapshot().output_requested);
  runtime.communication(true);
  CHECK(!runtime.acknowledge_fault(20U));
  CHECK(runtime.observe(SafeMeasurement(2U, 20U), 20U));
  CHECK(runtime.acknowledge_fault(20U));
  CHECK(runtime.history().fault_event_count() == 2U);
  auto acknowledged_event = runtime::FaultEvent{};
  CHECK(runtime.history().fault_event_at(1U, &acknowledged_event));
  CHECK(acknowledged_event.kind == runtime::FaultEventKind::Acknowledged);
  CHECK(acknowledged_event.fault == SafetyFault::CommunicationLost);
  CHECK(acknowledged_event.timestamp_valid);
  CHECK(runtime.snapshot().state == SafetyState::Ready);
  CHECK(!runtime.snapshot().output_requested);
  CHECK(!runtime.request_enable(121U));

  CHECK(runtime.setpoints(2.0F, 0.5F));
  CHECK(runtime.observe(SafeMeasurement(3U, 30U), 30U));
  CHECK(runtime.history().measurement_count() == 3U);
  CHECK(runtime.request_enable(30U));
  CHECK(!runtime.observe(SafeMeasurement(4U, 1U), 200U));
  CHECK(runtime.snapshot().fault == SafetyFault::StaleTelemetry);
  CHECK(!runtime.snapshot().output_requested);

  runtime.request_disable();
  CHECK(!runtime.snapshot().output_requested);
  runtime.watchdog_reset();
  CHECK(runtime.history().fault_event_count() >= 4U);
  CHECK(!runtime.snapshot().booted);
  CHECK(runtime.snapshot().state == SafetyState::BootSafe);
  CHECK(!runtime.request_enable(40U));
  CHECK(runtime.boot() == BootResult::StartedFaultLatched);
  CHECK(!runtime.request_enable(40U));
  CHECK(!runtime.snapshot().output_requested);

  auto future_schema = TestConfig();
  future_schema.schema_version = config::kSchemaVersion + 1U;
  DeviceRuntime unsupported(future_schema);
  CHECK(!unsupported.snapshot().configuration_valid);
  CHECK(unsupported.boot(PassingChecks()) == BootResult::StartedFaultLatched);
  CHECK(unsupported.snapshot().fault == SafetyFault::InvalidConfiguration);

  std::cout << "Device runtime transition checks PASS" << std::endl;
  return 0;
}
