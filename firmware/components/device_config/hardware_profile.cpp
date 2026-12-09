#include "smartbenchpsu/hardware_profile.hpp"

namespace smartbenchpsu::config {
namespace {

template <std::size_t N>
bool terminated(const std::array<char, N>& value) {
  for (char character : value) {
    if (character == '\0') {
      return true;
    }
  }
  return false;
}

template <std::size_t N>
bool empty(const std::array<char, N>& value) {
  for (char character : value) {
    if (character != '\0') {
      return false;
    }
  }
  return true;
}

bool any_capability(const HardwareCapabilities& capabilities) {
  return capabilities.dps_uart_read_only ||
         capabilities.physical_output_control || capabilities.ps_on_control ||
         capabilities.fan_control || capabilities.local_controls ||
         capabilities.thermal_monitoring;
}

bool any_evidence(const HardwareProfile& profile) {
  return profile.isolation_verified || profile.independent_cutoff_verified ||
         profile.independent_ovp_verified || profile.ps_on_polarity_verified ||
         profile.ps_on_reset_inactive_verified ||
         profile.dps_uart_electrical_verified ||
         profile.dps_readonly_protocol_verified ||
         profile.output_control_path_verified ||
         profile.fan_control_path_verified || profile.local_controls_verified ||
         profile.thermal_sensor_verified;
}

}  // namespace

bool valid(const HardwareProfile& profile) {
  if (profile.schema_version != kHardwareProfileSchemaVersion ||
      !terminated(profile.profile_id) || !terminated(profile.board_revision) ||
      !terminated(profile.qualification_record)) {
    return false;
  }

  switch (profile.qualification) {
    case ProfileQualification::Unconfigured:
      return empty(profile.profile_id) && empty(profile.board_revision) &&
             empty(profile.qualification_record) &&
             !any_capability(profile.capabilities) && !any_evidence(profile);
    case ProfileQualification::Unqualified:
      return !any_capability(profile.capabilities) && !any_evidence(profile);
    case ProfileQualification::PhysicallyQualified:
      return !empty(profile.profile_id) && !empty(profile.board_revision) &&
             !empty(profile.qualification_record);
  }
  return false;
}

bool can_read_dps_uart(const HardwareProfile& profile) {
  return valid(profile) &&
         profile.qualification == ProfileQualification::PhysicallyQualified &&
         profile.capabilities.dps_uart_read_only && profile.isolation_verified &&
         profile.dps_uart_electrical_verified &&
         profile.dps_readonly_protocol_verified;
}

bool can_control_output(const HardwareProfile& profile) {
  return valid(profile) &&
         profile.qualification == ProfileQualification::PhysicallyQualified &&
         profile.capabilities.physical_output_control &&
         profile.isolation_verified && profile.independent_cutoff_verified &&
         profile.independent_ovp_verified &&
         profile.output_control_path_verified;
}

bool can_control_ps_on(const HardwareProfile& profile) {
  return valid(profile) &&
         profile.qualification == ProfileQualification::PhysicallyQualified &&
         profile.capabilities.ps_on_control && profile.isolation_verified &&
         profile.ps_on_polarity_verified &&
         profile.ps_on_reset_inactive_verified;
}

bool can_control_fan(const HardwareProfile& profile) {
  return valid(profile) &&
         profile.qualification == ProfileQualification::PhysicallyQualified &&
         profile.capabilities.fan_control && profile.isolation_verified &&
         profile.fan_control_path_verified;
}

bool can_read_local_controls(const HardwareProfile& profile) {
  return valid(profile) &&
         profile.qualification == ProfileQualification::PhysicallyQualified &&
         profile.capabilities.local_controls && profile.local_controls_verified;
}

bool can_monitor_thermal(const HardwareProfile& profile) {
  return valid(profile) &&
         profile.qualification == ProfileQualification::PhysicallyQualified &&
         profile.capabilities.thermal_monitoring &&
         profile.thermal_sensor_verified;
}

}  // namespace smartbenchpsu::config
