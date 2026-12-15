#pragma once

#include <cstdint>

namespace smartbenchpsu {

enum class SafetyState : std::uint8_t {
  BootSafe,
  Ready,
  OutputEnabled,
  FaultLatched,
};

enum class SafetyFault : std::uint8_t {
  None,
  InvalidConfiguration,
  SelfTestFailed,
  InterlockOpen,
  CommunicationLost,
  StaleTelemetry,
  InvalidMeasurement,
  OverVoltage,
  OverCurrent,
  OverPower,
  OverTemperature,
  CoolingFailed,
  OutputMismatch,
};

struct SafetyLimits {
  float max_voltage_v{0.0F};
  float max_current_a{0.0F};
  float max_power_w{0.0F};
  float max_temperature_c{0.0F};
  std::uint64_t max_measurement_age_ms{0};
};

struct Measurement {
  float voltage_v{0.0F};
  float current_a{0.0F};
  float temperature_c{25.0F};
  std::uint64_t captured_at_ms{0};
  std::uint64_t sequence{0};
};

struct Setpoints {
  float voltage_v{0.0F};
  float current_a{0.0F};
};

// Platform-independent policy core. It does not drive GPIO, UART, a relay,
// the DPS5005, or an independent physical disconnect. Integrators must map
// requests to a separately qualified hardware path and preserve that boundary.
class SafetyCore final {
 public:
  explicit SafetyCore(SafetyLimits limits);

  void startup(bool self_test_passed, bool interlock_closed,
               bool communication_healthy);
  void watchdog_reset();
  bool setpoints(float voltage_v, float current_a);
  bool observe(const Measurement& measurement, std::uint64_t now_ms);
  void poll(std::uint64_t now_ms);
  bool enable(std::uint64_t now_ms);
  void disable();
  void reject_sample(SafetyFault reason, std::uint64_t now_ms);
  void interlock(bool closed, std::uint64_t now_ms = 0);
  void communication(bool healthy, std::uint64_t now_ms = 0);
  bool clear_fault(bool explicit_acknowledgement, std::uint64_t now_ms);

  SafetyState state() const { return state_; }
  SafetyFault fault() const { return fault_; }
  bool output_requested() const { return output_requested_; }
  bool interlock_closed() const { return interlock_closed_; }
  bool communication_healthy() const { return communication_healthy_; }
  bool valid_configuration() const { return configuration_valid_; }
  Setpoints requested_setpoints() const { return setpoints_; }

 private:
  bool measurement_fresh(std::uint64_t now_ms) const;
  void trip(SafetyFault fault);

  SafetyLimits limits_;
  SafetyState state_{SafetyState::BootSafe};
  SafetyFault fault_{SafetyFault::None};
  Setpoints setpoints_{};
  std::uint64_t recovery_ms_{0};
  Measurement measurement_{};
  bool has_measurement_{false};
  bool has_sequence_{false};
  bool output_requested_{false};
  bool interlock_closed_{false};
  bool communication_healthy_{false};
  bool configuration_valid_{false};
  bool self_test_passed_{false};
  std::uint64_t last_sequence_{0};
};

}  // namespace smartbenchpsu
