#pragma once
#include "smartbenchpsu/device_runtime.hpp"

namespace smartbenchpsu::runtime {

// Logical requests only. No pin assignments or claims about power removal.
// A separate physical interlock must remove energy even if this task freezes.
struct SupplyFeedback {
  std::uint64_t captured_ms{};
  bool valid{}, interlock_closed{}, atx_good{}, boost_good{}, output_off_confirmed{};
};
struct SupplyIntent { bool atx_run{}, boost_run{}, permit_output{}; };

class PowerSequence final {
 public:
  enum class State { Locked, Standby, StartingAtx, StartingBoost, Ready, Tripped };
  enum class Input { Observe, LocalReset, Start, Stop, Emergency };
  PowerSequence(const config::HardwareProfile& profile, bool boost_qualified,
                std::uint64_t max_age, std::uint64_t timeout)
      : qualified_(config::can_control_ps_on(profile) && config::can_control_output(profile) &&
                   boost_qualified && max_age && timeout), age_(max_age), timeout_(timeout) {}
  State state() const { return state_; }
  SupplyIntent step(Input action, SupplyFeedback f, std::uint64_t now) {
    if (!qualified_) return {};
    const bool invalid = !f.valid || !f.interlock_closed || now < last_ || f.captured_ms > now ||
                         now - f.captured_ms > age_ || f.captured_ms < capture_;
    if (now > last_) last_ = now;
    if (invalid || action == Input::Emergency) return trip();
    capture_ = f.captured_ms;
    const bool cold = f.output_off_confirmed && !f.atx_good && !f.boost_good;
    if (action == Input::Stop) {
      if (state_ != State::Tripped) state_ = State::Locked;
      since_ = now;
      return {};
    }
    if (state_ == State::Locked || state_ == State::Tripped) {
      if (action == Input::LocalReset && cold && capture_ > since_) {
        state_ = State::Standby;
        since_ = now;
      }
      return {};
    }
    if (state_ == State::Standby) {
      if (!cold) return trip();
      if (action != Input::Start || capture_ <= since_) return {};
      state_ = State::StartingAtx;
      since_ = now;
      return {true,false,false};
    }
    if (state_ == State::Ready) {
      if (!f.atx_good || !f.boost_good) return trip();
      return {true,true,true};
    }
    if (!f.output_off_confirmed || now - since_ >= timeout_) return trip();
    if (state_ == State::StartingAtx) {
      if (f.boost_good) return trip();
      if (!f.atx_good || capture_ <= since_) return {true,false,false};
      state_ = State::StartingBoost;
      since_ = now;
      return {true,true,false};
    }
    if (!f.atx_good) return trip();
    if (!f.boost_good || capture_ <= since_) return {true,true,false};
    state_ = State::Ready;
    return {true,true,true};
  }

  // The supervisor calls this on every tick, including during network loss.
  // permit_output is an interlock permission, never an enable request.
  SupplyIntent supervise(DeviceRuntime& device, Input action, SupplyFeedback f, std::uint64_t now) {
    device.poll(now);
    const auto snapshot = device.snapshot();
    if (!snapshot.booted || !snapshot.output_control_capable ||
        snapshot.state == SafetyState::FaultLatched) action = Input::Emergency;
    auto intent = step(action, f, now);
    if (!intent.permit_output) device.request_disable();
    if (state_ == State::Tripped) device.interlock(false, now);
    return intent;
  }

 private:
  SupplyIntent trip() {
    state_ = State::Tripped;
    since_ = last_;
    return {};
  }
  const bool qualified_;
  const std::uint64_t age_, timeout_;
  State state_{State::Locked};
  std::uint64_t last_{}, capture_{}, since_{};
};
}  // namespace smartbenchpsu::runtime
