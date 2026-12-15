#pragma once

#include "smartbenchpsu/device_runtime.hpp"
#include "smartbenchpsu/dps5005_read_client.hpp"
#include "smartbenchpsu/hardware_services.hpp"
#include "smartbenchpsu/readback.hpp"

#include <atomic>

namespace smartbenchpsu::runtime {

struct MonitorConfig {
  std::uint8_t address{};
  std::uint16_t firmware_raw{};
  std::uint32_t timeout_ms{};
  std::uint64_t max_age_ms{};
  float fan_stop_c{}, fan_start_c{}, trip_c{};
};

struct Observation {
  dps5005::ReadResult dps{};
  std::uint64_t started_ms{};
  hardware::ServiceResult sensor{hardware::ServiceResult::Unsupported};
  hardware::TemperatureReading temperature{};
  readback::OutputReadback independent{readback::OutputReadback::Unknown};
  std::uint64_t independent_ms{};
};

// One worker and one runtime owner. A full slot latches a loss instead of
// overwriting a potentially unsafe sample. Only the owner may drain it.
class ObservationSlot final {
 public:
  enum class Result { Empty, Sample, Lost };
  bool submit(const Observation& sample) {
    if (full_.load(std::memory_order_acquire)) {
      lost_.store(true, std::memory_order_release);
      return false;
    }
    item_ = sample;
    full_.store(true, std::memory_order_release);
    return true;
  }
  Result take(Observation& out) {
    if (!full_.load(std::memory_order_acquire)) {
      out = {};
      return lost_.exchange(false) ? Result::Lost : Result::Empty;
    }
    out = item_;
    full_.store(false, std::memory_order_release);
    if (lost_.exchange(false)) {
      out = {};
      return Result::Lost;
    }
    return Result::Sample;
  }
 private:
  Observation item_{};
  std::atomic<bool> full_{false}, lost_{false};
};

// Worker-side, one bounded read. No UART transaction on an unqualified profile.
dps5005::ReadResult acquire(const config::HardwareProfile&, const MonitorConfig&,
                            dps5005::ExchangeFunction, void*);

// Owned by the runtime task. Never perform a blocking exchange in this task.
class BenchMonitor final {
 public:
  BenchMonitor(DeviceRuntime& runtime, const config::HardwareProfile& profile,
               hardware::BoardServices& board, MonitorConfig settings);
  bool accept(const Observation& sample, std::uint64_t now);
  void service(ObservationSlot& slot, std::uint64_t now);
  void poll(std::uint64_t now);
  readback::Reading reading(std::uint64_t now) const;
 private:
  bool reject(SafetyFault reason, std::uint64_t now);
  bool fan(hardware::FanRequest request);
  DeviceRuntime& device_;
  hardware::GuardedBoardServices board_;
  MonitorConfig config_;
  bool enabled_{}, seen_{}, link_lost_{};
  std::uint64_t last_start_{}, loss_ms_{}, sequence_{}, last_now_{};
  hardware::FanRequest fan_{hardware::FanRequest::NoChange};
  readback::Reading current_{};
};

}  // namespace smartbenchpsu::runtime
