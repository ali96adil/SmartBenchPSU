#pragma once
#include <cmath>
#include "smartbenchpsu/device_runtime.hpp"

namespace smartbenchpsu::runtime {

// Four transitions per detent. Start at rest (00) after polarity normalization.
// A skipped state, change of axis or sample gap discards any partial detent.
class SetpointEncoder final {
 public:
  enum class Axis { Voltage, Current };
  enum class Result { Idle, Reset, Applied, Rejected };
  explicit SetpointEncoder(DeviceRuntime& device) : device_(device) {}
  Result sample(unsigned ab, Axis axis, std::uint64_t now) {
    if (ab > 3 || device_.snapshot().state != SafetyState::Ready ||
        (axis != Axis::Voltage && axis != Axis::Current)) {
      armed_ = false;
      return Result::Rejected;
    }
    if (!armed_ || now < last_ || now - last_ > 100 || axis != axis_ || (ab ^ previous_) == 3) {
      armed_ = ab == 0;
      previous_ = ab;
      axis_ = axis;
      last_ = now;
      count_ = 0;
      return Result::Reset;
    }
    static constexpr int steps[4][4] = {{0,1,-1,0},{-1,0,0,1},{1,0,0,-1},{0,-1,1,0}};
    count_ += steps[previous_][ab];
    previous_ = ab;
    last_ = now;
    if (ab != 0) return Result::Idle;
    const int delta = count_;
    count_ = 0;
    if (delta != 4 && delta != -4) return Result::Idle;
    auto target = device_.requested_setpoints();
    float& value = axis == Axis::Voltage ? target.voltage_v : target.current_a;
    // UI increments in millivolts or milliamps, unrelated to protocol scaling.
    const int increment = axis == Axis::Voltage ? 10 : 1;
    value = std::round(value * 1000.0F + (delta > 0 ? increment : -increment)) / 1000.0F;
    return device_.setpoints(target.voltage_v, target.current_a) ? Result::Applied : Result::Rejected;
  }

 private:
  DeviceRuntime& device_;
  Axis axis_{Axis::Voltage};
  bool armed_{};
  unsigned previous_{};
  int count_{};
  std::uint64_t last_{};
};
}  // namespace smartbenchpsu::runtime
