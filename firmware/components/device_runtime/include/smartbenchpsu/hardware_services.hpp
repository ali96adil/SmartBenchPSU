#pragma once

#include "smartbenchpsu/hardware_profile.hpp"

#include <cstdint>

namespace smartbenchpsu::hardware {

enum class ServiceResult : std::uint8_t {
  Ok,
  Unsupported,
  InvalidArgument,
  Failed,
};

struct LocalControls {
  bool enable_pressed{false};
  bool disable_pressed{false};
  bool standby_pressed{false};
  std::uint64_t captured_at_ms{0};
};

struct TemperatureReading {
  float celsius{0.0F};
  std::uint64_t captured_at_ms{0};
};

enum class FanRequest : std::uint8_t { NoChange, Stop, Run };
enum class AtxPowerRequest : std::uint8_t { NoChange, Standby, Run };
enum class StandbyAvailability : std::uint8_t { Unknown, Unavailable, Available };

// Abstract board service boundary. A real implementation requires a reviewed
// board-specific profile and physical qualification; this interface assigns
// no GPIO, signal polarity, threshold, or timing value.
class BoardServices {
 public:
  virtual ~BoardServices() = default;
  virtual ServiceResult read_local_controls(LocalControls* controls) = 0;
  virtual ServiceResult read_temperature(TemperatureReading* reading) = 0;
  virtual ServiceResult request_fan(FanRequest request) = 0;
  virtual ServiceResult request_atx_power(AtxPowerRequest request) = 0;
  virtual ServiceResult read_standby(StandbyAvailability* availability) = 0;
};

// Safe scaffold used by firmware until a qualified board implementation
// exists. It performs no I/O and never infers a current power state.
class UnavailableBoardServices final : public BoardServices {
 public:
  ServiceResult read_local_controls(LocalControls* controls) override;
  ServiceResult read_temperature(TemperatureReading* reading) override;
  ServiceResult request_fan(FanRequest request) override;
  ServiceResult request_atx_power(AtxPowerRequest request) override;
  ServiceResult read_standby(StandbyAvailability* availability) override;
};

// Capability gate that denies a service call before it reaches the board port.
class GuardedBoardServices final {
 public:
  GuardedBoardServices(const config::HardwareProfile& profile,
                       BoardServices& services);

  ServiceResult read_local_controls(LocalControls* controls);
  ServiceResult read_temperature(TemperatureReading* reading);
  ServiceResult request_fan(FanRequest request);
  ServiceResult request_atx_power(AtxPowerRequest request);
  ServiceResult read_standby(StandbyAvailability* availability);

 private:
  config::HardwareProfile profile_;
  BoardServices& services_;
};

}  // namespace smartbenchpsu::hardware
