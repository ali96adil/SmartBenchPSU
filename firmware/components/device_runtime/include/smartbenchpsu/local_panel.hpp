#pragma once

#include "smartbenchpsu/device_runtime.hpp"
#include "smartbenchpsu/hardware_services.hpp"

namespace smartbenchpsu::runtime {

enum class PanelEvent {
  None, InputLost, DisableRequested, ShortEnableIgnored, EnableAccepted,
  EnableRejected, StandbyRequested
};

// One serialized runtime owner. Construct a fresh panel at each boot.
// Times are software defaults for evaluation, not board timing guarantees.
class LocalPanel final {
 public:
  static constexpr std::uint64_t kReleaseMs = 30;
  static constexpr std::uint64_t kHoldMs = 800;
  static constexpr std::uint64_t kMaxGapMs = 100;
  LocalPanel(DeviceRuntime& device, hardware::GuardedBoardServices& board)
      : device_(device), board_(board) {}
  LocalPanel(const LocalPanel&) = delete;
  LocalPanel& operator=(const LocalPanel&) = delete;

  PanelEvent poll(std::uint64_t now_ms);

 private:
  enum class State { Blocked, Releasing, Armed, EnableHeld, StandbyHeld };
  DeviceRuntime& device_;
  hardware::GuardedBoardServices& board_;
  State state_{State::Blocked};
  bool sampled_{false};
  std::uint64_t previous_ms_{}, previous_capture_{}, since_{}, owner_since_{};
};

}  // namespace smartbenchpsu::runtime
