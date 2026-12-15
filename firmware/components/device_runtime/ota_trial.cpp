#include "smartbenchpsu/ota_trial.hpp"

namespace smartbenchpsu::update {

Outcome BootTrial::reject(bool off) {
  // Do not reboot if physical isolation, partition state or fallback is uncertain.
  outcome_ = Outcome::RecoveryRequired;
  if (off && port_.running() == Image::Pending && port_.recovery_available() &&
      port_.request_rollback())
    outcome_ = Outcome::RollbackRequested;
  return outcome_;
}

Outcome BootTrial::start(const CandidateFacts& facts, std::uint64_t now,
                         std::uint64_t timeout) {
  if (outcome_ != Outcome::Unchecked) return outcome_;
  const auto image = port_.running();
  if (image == Image::Factory || image == Image::Valid)
    return outcome_ = Outcome::Normal;
  if (image != Image::Pending || !facts.partition_layout_qualified ||
      !facts.recovery_path_qualified || !facts.output_off_confirmed ||
      !port_.recovery_available())
    return outcome_ = Outcome::RecoveryRequired;
  if (timeout > kMaxTrialMs || !policy_.accept(facts) ||
      !policy_.mark_staged_externally(facts.output_off_confirmed) ||
      !policy_.begin_trial(facts.output_off_confirmed, now, timeout))
    return reject(facts.output_off_confirmed);
  return outcome_ = Outcome::Testing;
}

Outcome BootTrial::poll(std::uint64_t now, bool off) {
  if (outcome_ != Outcome::Testing) return outcome_;
  policy_.poll(now, off);
  if (policy_.state() == State::RollbackRequired) return reject(off);
  return outcome_;
}

Outcome BootTrial::finish(Health health, std::uint64_t now, bool off) {
  if (poll(now, off) != Outcome::Testing) return outcome_;
  if (!policy_.confirm_health(health.self_test_passed, health.config_valid,
                              health.runtime_ready, off, now))
    return reject(off);
  if (port_.running() != Image::Pending || !port_.recovery_available())
    return outcome_ = Outcome::RecoveryRequired;
  // An ambiguous write must never invalidate a partition already marked valid.
  const bool written = port_.confirm();
  const auto readback = port_.running();
  if (written && readback == Image::Valid) return outcome_ = Outcome::Confirmed;
  if (readback == Image::Pending) return reject(off);
  return outcome_ = Outcome::RecoveryRequired;
}

}  // namespace smartbenchpsu::update
