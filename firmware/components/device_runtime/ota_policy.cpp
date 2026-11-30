#include "smartbenchpsu/ota_policy.hpp"

namespace smartbenchpsu::update {

CandidateDecision assess_candidate(const CandidateFacts& facts) {
  if (!facts.signature_verified) return CandidateDecision::RejectSignature;
  if (!facts.digest_verified) return CandidateDecision::RejectDigest;
  if (!facts.target_matches) return CandidateDecision::RejectTarget;
  if (facts.candidate_version <= facts.installed_version)
    return CandidateDecision::RejectVersion;
  if (!facts.partition_layout_qualified)
    return CandidateDecision::RejectLayoutEvidence;
  if (!facts.recovery_path_qualified)
    return CandidateDecision::RejectRecoveryEvidence;
  if (!facts.output_off_confirmed)
    return CandidateDecision::RejectOutputState;
  return CandidateDecision::AcceptForReview;
}

bool UpdatePolicy::accept(const CandidateFacts& facts) {
  if (state_ != State::Idle ||
      assess_candidate(facts) != CandidateDecision::AcceptForReview) {
    return false;
  }
  state_ = State::AcceptedForReview;
  return true;
}

bool UpdatePolicy::mark_staged_externally() {
  if (state_ != State::AcceptedForReview) return false;
  state_ = State::StagedExternally;
  return true;
}

bool UpdatePolicy::begin_trial(bool output_off_confirmed) {
  if (state_ != State::StagedExternally) return false;
  if (!output_off_confirmed) {
    state_ = State::RollbackRequired;
    return false;
  }
  state_ = State::TrialBoot;
  return true;
}

bool UpdatePolicy::confirm_health(bool self_test_passed, bool config_valid,
                                  bool runtime_ready) {
  if (state_ != State::TrialBoot) return false;
  if (!self_test_passed || !config_valid || !runtime_ready) {
    state_ = State::RollbackRequired;
    return false;
  }
  state_ = State::Confirmed;
  return true;
}

void UpdatePolicy::watchdog_reset() {
  if (state_ == State::TrialBoot || state_ == State::StagedExternally) {
    state_ = State::RollbackRequired;
  }
}

}  // namespace smartbenchpsu::update
