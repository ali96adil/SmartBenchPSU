#include "smartbenchpsu/ota_policy.hpp"

#include <iostream>

using namespace smartbenchpsu::update;

#define CHECK(condition)                                                       \
  do {                                                                         \
    if (!(condition)) {                                                        \
      std::cerr << "CHECK failed at line " << __LINE__ << ": " #condition     \
                << std::endl;                                                  \
      return 1;                                                                \
    }                                                                          \
  } while (false)

namespace {
CandidateFacts Ready() { return {true, true, true, true, true, true, 1U, 2U}; }
}

int main() {
  CHECK(assess_candidate(CandidateFacts{}) == CandidateDecision::RejectSignature);
  auto facts = Ready();
  CHECK(assess_candidate(facts) == CandidateDecision::AcceptForReview);
  facts.digest_verified = false;
  CHECK(assess_candidate(facts) == CandidateDecision::RejectDigest);
  facts = Ready();
  facts.target_matches = false;
  CHECK(assess_candidate(facts) == CandidateDecision::RejectTarget);
  facts = Ready();
  facts.candidate_version = facts.installed_version;
  CHECK(assess_candidate(facts) == CandidateDecision::RejectVersion);
  facts = Ready();
  facts.partition_layout_qualified = false;
  CHECK(assess_candidate(facts) == CandidateDecision::RejectLayoutEvidence);
  facts = Ready();
  facts.recovery_path_qualified = false;
  CHECK(assess_candidate(facts) == CandidateDecision::RejectRecoveryEvidence);
  facts = Ready();
  facts.output_off_confirmed = false;
  CHECK(assess_candidate(facts) == CandidateDecision::RejectOutputState);

  UpdatePolicy policy;
  CHECK(policy.state() == State::Idle);
  CHECK(!policy.mark_staged_externally());
  CHECK(policy.accept(Ready()));
  CHECK(policy.state() == State::AcceptedForReview);
  CHECK(!policy.accept(Ready()));
  CHECK(policy.mark_staged_externally());
  CHECK(!policy.begin_trial(false));
  CHECK(policy.state() == State::RollbackRequired);
  CHECK(!policy.confirm_health(true, true, true));

  UpdatePolicy healthy;
  CHECK(healthy.accept(Ready()));
  CHECK(healthy.mark_staged_externally());
  CHECK(healthy.begin_trial(true));
  CHECK(healthy.state() == State::TrialBoot);
  CHECK(!healthy.confirm_health(true, false, true));
  CHECK(healthy.state() == State::RollbackRequired);

  UpdatePolicy confirmed;
  CHECK(confirmed.accept(Ready()));
  CHECK(confirmed.mark_staged_externally());
  CHECK(confirmed.begin_trial(true));
  CHECK(confirmed.confirm_health(true, true, true));
  CHECK(confirmed.state() == State::Confirmed);
  confirmed.watchdog_reset();
  CHECK(confirmed.state() == State::Confirmed);

  UpdatePolicy interrupted;
  CHECK(interrupted.accept(Ready()));
  CHECK(interrupted.mark_staged_externally());
  interrupted.watchdog_reset();
  CHECK(interrupted.state() == State::RollbackRequired);

  std::cout << "OTA policy checks PASS" << std::endl;
  return 0;
}
