#include "smartbenchpsu/local_panel.hpp"

namespace smartbenchpsu::runtime {

PanelEvent LocalPanel::poll(std::uint64_t now) {
  device_.poll(now);
  hardware::LocalControls keys{};
  const auto result = board_.read_local_controls(&keys);
  const auto at = keys.captured_at_ms;
  if (result != hardware::ServiceResult::Ok || at > now || now - at > kMaxGapMs ||
      (sampled_ && (now < previous_ms_ || now - previous_ms_ > kMaxGapMs ||
                    at <= previous_capture_ || at - previous_capture_ > kMaxGapMs))) {
    device_.request_disable();
    sampled_ = false;
    state_ = State::Blocked;
    return PanelEvent::InputLost;
  }
  sampled_ = true;
  previous_ms_ = now;
  previous_capture_ = at;
  if (keys.disable_pressed || (keys.standby_pressed && keys.enable_pressed)) {
    device_.request_disable();
    state_ = State::Blocked;
    return PanelEvent::DisableRequested;
  }
  if (!keys.enable_pressed && !keys.standby_pressed) {
    const bool short_enable = state_ == State::EnableHeld;
    if (state_ == State::Releasing) {
      if (at - since_ >= kReleaseMs && now - owner_since_ >= kReleaseMs) state_ = State::Armed;
    } else if (state_ != State::Armed) {
      state_ = State::Releasing;
      since_ = at;
      owner_since_ = now;
    }
    return short_enable ? PanelEvent::ShortEnableIgnored : PanelEvent::None;
  }

  // Standby always clears the software request, even on the first sample.
  // A long press emits only a UI intent and never drives PS_ON.
  if (keys.standby_pressed) device_.request_disable();
  const auto held = keys.standby_pressed ? State::StandbyHeld : State::EnableHeld;
  if (state_ == State::Armed) {
    state_ = held;
    since_ = at;
    owner_since_ = now;
  }
  if (state_ != held) {
    state_ = State::Blocked;
    return keys.standby_pressed ? PanelEvent::DisableRequested : PanelEvent::None;
  }
  if (held == State::EnableHeld && device_.snapshot().state != SafetyState::Ready) {
    state_ = State::Blocked;
    return PanelEvent::EnableRejected;
  }
  if (at - since_ < kHoldMs || now - owner_since_ < kHoldMs)
    return keys.standby_pressed ? PanelEvent::DisableRequested : PanelEvent::None;
  state_ = State::Blocked;
  if (keys.standby_pressed) return PanelEvent::StandbyRequested;
  return device_.request_enable(now) ? PanelEvent::EnableAccepted : PanelEvent::EnableRejected;
}

}  // namespace smartbenchpsu::runtime
