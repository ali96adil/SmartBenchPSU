#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace smartbenchpsu::config {

constexpr std::uint16_t kHardwareProfileSchemaVersion = 1;

enum class ProfileQualification : std::uint8_t {
  Unconfigured,
  Unqualified,
  PhysicallyQualified,
};

struct HardwareCapabilities {
  bool dps_uart_read_only{false};
  bool physical_output_control{false};
  bool ps_on_control{false};
  bool fan_control{false};
  bool local_controls{false};
  bool thermal_monitoring{false};
};

// Describes evidence-gated capabilities only. There are intentionally no pin,
// polarity, voltage, current or timing fields to guess for an unidentified board.
struct HardwareProfile {
  std::uint16_t schema_version{kHardwareProfileSchemaVersion};
  ProfileQualification qualification{ProfileQualification::Unconfigured};
  std::array<char, 24> profile_id{};
  std::array<char, 16> board_revision{};
  std::array<char, 32> qualification_record{};
  HardwareCapabilities capabilities{};
  bool isolation_verified{false};
  bool independent_cutoff_verified{false};
  bool independent_ovp_verified{false};
  bool ps_on_polarity_verified{false};
  bool ps_on_reset_inactive_verified{false};
  bool dps_uart_electrical_verified{false};
  bool dps_readonly_protocol_verified{false};
  bool output_control_path_verified{false};
  bool fan_control_path_verified{false};
  bool local_controls_verified{false};
  bool thermal_sensor_verified{false};
};

bool valid(const HardwareProfile& profile);
bool can_read_dps_uart(const HardwareProfile& profile);
bool can_control_output(const HardwareProfile& profile);
bool can_control_ps_on(const HardwareProfile& profile);
bool can_control_fan(const HardwareProfile& profile);
bool can_read_local_controls(const HardwareProfile& profile);
bool can_monitor_thermal(const HardwareProfile& profile);

}  // namespace smartbenchpsu::config
