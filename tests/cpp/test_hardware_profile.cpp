#include "smartbenchpsu/hardware_profile.hpp"

#include <algorithm>
#include <cstring>
#include <iostream>

using namespace smartbenchpsu::config;

#define CHECK(condition)                                                       \
  do {                                                                         \
    if (!(condition)) {                                                        \
      std::cerr << "CHECK failed at line " << __LINE__ << ": " #condition     \
                << std::endl;                                                  \
      return 1;                                                                \
    }                                                                          \
  } while (false)

namespace {

template <std::size_t N>
void SetText(std::array<char, N>* field, const char* text) {
  const std::size_t length = std::strlen(text);
  std::copy_n(text, std::min(length, N - 1U), field->begin());
}

HardwareProfile Fixture() {
  HardwareProfile profile{};
  profile.qualification = ProfileQualification::PhysicallyQualified;
  SetText(&profile.profile_id, "synthetic-test-profile");
  SetText(&profile.board_revision, "fixture-r1");
  SetText(&profile.qualification_record, "host-test-only");
  profile.capabilities.dps_uart_read_only = true;
  profile.capabilities.physical_output_control = true;
  profile.capabilities.ps_on_control = true;
  profile.capabilities.fan_control = true;
  profile.capabilities.local_controls = true;
  profile.capabilities.thermal_monitoring = true;
  profile.isolation_verified = true;
  profile.independent_cutoff_verified = true;
  profile.independent_ovp_verified = true;
  profile.ps_on_polarity_verified = true;
  profile.ps_on_reset_inactive_verified = true;
  profile.dps_uart_electrical_verified = true;
  profile.dps_readonly_protocol_verified = true;
  profile.output_control_path_verified = true;
  profile.fan_control_path_verified = true;
  profile.local_controls_verified = true;
  profile.thermal_sensor_verified = true;
  return profile;
}

}  // namespace

int main() {
  const HardwareProfile defaults{};
  CHECK(valid(defaults));
  CHECK(!can_read_dps_uart(defaults));
  CHECK(!can_control_output(defaults));
  CHECK(!can_control_ps_on(defaults));
  CHECK(!can_control_fan(defaults));
  CHECK(!can_read_local_controls(defaults));
  CHECK(!can_monitor_thermal(defaults));

  auto profile = Fixture();
  CHECK(valid(profile));
  CHECK(can_read_dps_uart(profile));
  CHECK(can_control_output(profile));
  CHECK(can_control_ps_on(profile));
  CHECK(can_control_fan(profile));
  CHECK(can_read_local_controls(profile));
  CHECK(can_monitor_thermal(profile));

  auto missing_ps_on_polarity = profile;
  missing_ps_on_polarity.ps_on_polarity_verified = false;
  CHECK(!can_control_ps_on(missing_ps_on_polarity));
  auto missing_reset_state = profile;
  missing_reset_state.ps_on_reset_inactive_verified = false;
  CHECK(!can_control_ps_on(missing_reset_state));
  auto missing_fan_evidence = profile;
  missing_fan_evidence.fan_control_path_verified = false;
  CHECK(!can_control_fan(missing_fan_evidence));
  auto missing_local_evidence = profile;
  missing_local_evidence.local_controls_verified = false;
  CHECK(!can_read_local_controls(missing_local_evidence));
  auto missing_sensor_evidence = profile;
  missing_sensor_evidence.thermal_sensor_verified = false;
  CHECK(!can_monitor_thermal(missing_sensor_evidence));
  auto missing_uart_evidence = profile;
  missing_uart_evidence.dps_readonly_protocol_verified = false;
  CHECK(!can_read_dps_uart(missing_uart_evidence));
  auto missing_output_path = profile;
  missing_output_path.output_control_path_verified = false;
  CHECK(!can_control_output(missing_output_path));

  auto missing_cutoff = profile;
  missing_cutoff.independent_cutoff_verified = false;
  CHECK(valid(missing_cutoff));
  CHECK(!can_control_output(missing_cutoff));
  CHECK(can_read_dps_uart(missing_cutoff));

  auto missing_ovp = profile;
  missing_ovp.independent_ovp_verified = false;
  CHECK(!can_control_output(missing_ovp));

  auto unqualified = profile;
  unqualified.qualification = ProfileQualification::Unqualified;
  CHECK(!valid(unqualified));
  CHECK(!can_control_output(unqualified));

  auto missing_revision = profile;
  missing_revision.board_revision = {};
  CHECK(!valid(missing_revision));

  auto wrong_schema = profile;
  ++wrong_schema.schema_version;
  CHECK(!valid(wrong_schema));

  auto unterminated = profile;
  unterminated.profile_id.fill('x');
  CHECK(!valid(unterminated));

  std::cout << "Hardware profile schema checks PASS" << std::endl;
  return 0;
}
