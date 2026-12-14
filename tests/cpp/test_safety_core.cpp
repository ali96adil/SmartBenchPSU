#include "smartbenchpsu/safety_core.hpp"

#include <cassert>
#include <cstdint>
#include <limits>

using smartbenchpsu::Measurement;
using smartbenchpsu::SafetyCore;
using smartbenchpsu::SafetyFault;
using smartbenchpsu::SafetyLimits;
using smartbenchpsu::SafetyState;

namespace {
SafetyLimits test_limits() { return {50.0F, 5.0F, 250.0F, 80.0F, 2000}; }

void prepare(SafetyCore& core, std::uint64_t now = 1000) {
  core.startup(true, true, true);
  assert(core.setpoints(12.0F, 2.0F));
  assert(core.observe({0.0F, 0.0F, 25.0F, now, 1}, now));
}

void boot_requires_explicit_enable_and_fresh_reading() {
  SafetyCore core(test_limits());
  core.startup(true, true, true);
  assert(core.state() == SafetyState::Ready);
  assert(!core.output_requested());
  assert(core.setpoints(5.0F, 1.0F));
  assert(!core.enable(100));
  assert(core.observe({0.0F, 0.0F, 25.0F, 100, 1}, 100));
  assert(core.enable(100));
  assert(core.state() == SafetyState::OutputEnabled);
}

void restart_is_safe_and_drops_setpoints() {
  SafetyCore core(test_limits());
  prepare(core);
  assert(core.enable(1000));
  core.watchdog_reset();
  assert(core.state() == SafetyState::BootSafe);
  assert(!core.output_requested());
  assert(core.requested_setpoints().voltage_v == 0.0F);
  assert(!core.enable(1001));
}

void limits_reject_without_mutating_existing_request() {
  SafetyCore core(test_limits());
  prepare(core);
  assert(!core.setpoints(50.0F, 5.5F));
  assert(core.requested_setpoints().voltage_v == 12.0F);
  assert(!core.setpoints(std::numeric_limits<float>::infinity(), 1.0F));
}

void stale_or_replayed_sample_cannot_enable() {
  SafetyCore core(test_limits());
  core.startup(true, true, true);
  assert(core.setpoints(5.0F, 1.0F));
  assert(core.observe({0.0F, 0.0F, 25.0F, 100, 5}, 100));
  assert(!core.observe({0.0F, 0.0F, 25.0F, 101, 5}, 101));
  assert(!core.enable(2201));
}

void stale_telemetry_trips_an_enabled_state_when_polled() {
  SafetyCore core(test_limits());
  prepare(core, 100);
  assert(core.enable(100));
  core.poll(2101);
  assert(core.fault() == SafetyFault::StaleTelemetry);
  assert(core.state() == SafetyState::FaultLatched);
  assert(!core.output_requested());
}

void invalid_or_stale_measurements_trip_immediately() {
  SafetyCore invalid(test_limits());
  prepare(invalid);
  assert(invalid.enable(1000));
  assert(!invalid.observe({std::numeric_limits<float>::quiet_NaN(), 0.0F,
                           25.0F, 1001, 2},
                          1001));
  assert(invalid.fault() == SafetyFault::InvalidMeasurement);
  assert(invalid.state() == SafetyState::FaultLatched);
  assert(!invalid.output_requested());
  assert(!invalid.clear_fault(true, 1001));
  assert(invalid.observe({0.0F, 0.0F, 25.0F, 1002, 2}, 1002));
  assert(invalid.clear_fault(true, 1002));

  SafetyCore stale(test_limits());
  prepare(stale, 100);
  assert(stale.enable(100));
  assert(!stale.observe({0.0F, 0.0F, 25.0F, 100, 2}, 2101));
  assert(stale.fault() == SafetyFault::StaleTelemetry);
  assert(!stale.output_requested());
}

void interlock_and_link_loss_latch_off() {
  SafetyCore core(test_limits());
  prepare(core);
  assert(core.enable(1000));
  core.interlock(false);
  assert(core.fault() == SafetyFault::InterlockOpen);
  assert(!core.output_requested());
  core.communication(false);
  assert(core.fault() == SafetyFault::InterlockOpen);
  core.interlock(true);
  core.communication(true);
  assert(!core.clear_fault(false, 1001));
  assert(core.observe({0.0F, 0.0F, 25.0F, 1001, 2}, 1001));
  assert(core.clear_fault(true, 1001));
  assert(core.enable(1001));
  core.communication(false);
  assert(core.fault() == SafetyFault::CommunicationLost);
  assert(!core.output_requested());
}

void measurements_trip_independent_safety_checks() {
  SafetyCore over_voltage(test_limits());
  over_voltage.startup(true, true, true);
  assert(!over_voltage.observe({51.0F, 0.0F, 25.0F, 100, 1}, 100));
  assert(over_voltage.fault() == SafetyFault::OverVoltage);
  assert(!over_voltage.output_requested());

  SafetyCore over_current(test_limits());
  over_current.startup(true, true, true);
  assert(!over_current.observe({0.0F, 5.1F, 25.0F, 100, 1}, 100));
  assert(over_current.fault() == SafetyFault::OverCurrent);

  SafetyCore over_power({50.0F, 5.0F, 100.0F, 80.0F, 2000});
  over_power.startup(true, true, true);
  assert(!over_power.observe({40.0F, 3.0F, 25.0F, 100, 1}, 100));
  assert(over_power.fault() == SafetyFault::OverPower);
  assert(!over_power.output_requested());

  SafetyCore hot(test_limits());
  hot.startup(true, true, true);
  assert(!hot.observe({0.0F, 0.0F, 81.0F, 100, 1}, 100));
  assert(hot.fault() == SafetyFault::OverTemperature);
}

void bad_configuration_and_self_test_fail_closed() {
  SafetyCore invalid({0.0F, 5.0F, 250.0F, 80.0F, 2000});
  assert(!invalid.valid_configuration());
  invalid.startup(true, true, true);
  assert(invalid.fault() == SafetyFault::InvalidConfiguration);
  assert(!invalid.observe({0.0F, 0.0F, 0.0F, 0, 1}, 0));
  assert(!invalid.setpoints(0.0F, 0.0F));
  assert(!invalid.enable(0));
  assert(!invalid.clear_fault(true, 0));
  assert(invalid.state() == SafetyState::FaultLatched);
  assert(invalid.fault() == SafetyFault::InvalidConfiguration);
  assert(!invalid.output_requested());

  SafetyCore core(test_limits());
  core.startup(false, true, true);
  assert(core.state() == SafetyState::FaultLatched);
  assert(core.fault() == SafetyFault::SelfTestFailed);
  assert(!core.output_requested());
}
}  // namespace

int main() {
  SafetyCore gap(test_limits());
  prepare(gap);
  assert(gap.enable(1000));
  assert(gap.observe({1, 1, 25, 3000, 2}, 3000));
  assert(!gap.observe({1, 1, 25, 5001, 3}, 5001));
  assert(gap.fault() == SafetyFault::StaleTelemetry);
  assert(!gap.output_requested());
  assert(!gap.clear_fault(true, 5001));

  SafetyCore recovery(test_limits());
  prepare(recovery);
  recovery.communication(false);
  assert(recovery.observe({1, 1, 25, 1010, 2}, 1010));
  recovery.communication(true);
  assert(!recovery.clear_fault(true, 1020));
  assert(recovery.observe({1, 1, 25, 1030, 3}, 1030));
  assert(recovery.clear_fault(true, 1030));
  assert(!recovery.observe({1, 1, 25, 1029, 4}, 1031));
  assert(recovery.fault() == SafetyFault::InvalidMeasurement);

  SafetyCore delayed(test_limits());
  prepare(delayed);
  delayed.interlock(false, 1001);
  delayed.interlock(true, 1100);
  assert(!delayed.observe({1, 1, 25, 1099, 2}, 1110));
  assert(!delayed.clear_fault(true, 1110));
  assert(delayed.observe({1, 1, 25, 1111, 3}, 1111));
  delayed.interlock(true, 1112);
  assert(delayed.clear_fault(true, 1112));
  assert(delayed.enable(1112));
  delayed.startup(true, true, true);
  assert(!delayed.output_requested());
  assert(delayed.state() == SafetyState::FaultLatched);
  delayed.watchdog_reset();
  prepare(delayed, 1);
  assert(delayed.enable(1));

  boot_requires_explicit_enable_and_fresh_reading();
  restart_is_safe_and_drops_setpoints();
  limits_reject_without_mutating_existing_request();
  stale_or_replayed_sample_cannot_enable();
  stale_telemetry_trips_an_enabled_state_when_polled();
  invalid_or_stale_measurements_trip_immediately();
  interlock_and_link_loss_latch_off();
  measurements_trip_independent_safety_checks();
  bad_configuration_and_self_test_fail_closed();
}
