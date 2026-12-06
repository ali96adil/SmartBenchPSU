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
