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
  CHECK(!policy.mark_staged_externally(true));
  CHECK(policy.accept(Ready()));
  CHECK(policy.state() == State::AcceptedForReview);
  CHECK(!policy.accept(Ready()));
  CHECK(policy.mark_staged_externally(true));
  CHECK(!policy.begin_trial(false, 10, 50));
  CHECK(policy.state() == State::RollbackRequired);
  CHECK(!policy.confirm_health(true, true, true, true, 59));

  UpdatePolicy healthy;
  CHECK(healthy.accept(Ready()));
  CHECK(healthy.mark_staged_externally(true));
  CHECK(healthy.begin_trial(true, 10, 50));
  CHECK(healthy.state() == State::TrialBoot);
  CHECK(!healthy.confirm_health(true, false, true, true, 59));
  CHECK(healthy.state() == State::RollbackRequired);

  UpdatePolicy confirmed;
  CHECK(confirmed.accept(Ready()));
  CHECK(confirmed.mark_staged_externally(true));
  CHECK(confirmed.begin_trial(true, 10, 50));
  CHECK(confirmed.confirm_health(true, true, true, true, 59));
  CHECK(confirmed.state() == State::Confirmed);
  confirmed.watchdog_reset();
  CHECK(confirmed.state() == State::Confirmed);

  UpdatePolicy interrupted;
  CHECK(interrupted.accept(Ready()));
  CHECK(interrupted.mark_staged_externally(true));
  interrupted.watchdog_reset();
  CHECK(interrupted.state() == State::RollbackRequired);

  UpdatePolicy reviewed;
  CHECK(reviewed.accept(Ready()));
  reviewed.watchdog_reset();
  CHECK(!reviewed.mark_staged_externally(true));
  CHECK(reviewed.accept(Ready()));
  CHECK(!reviewed.mark_staged_externally(false));
  CHECK(reviewed.state() == State::RollbackRequired);

  for (int scenario = 0; scenario < 7; ++scenario) {
    UpdatePolicy trial;
    CHECK(trial.accept(Ready()));
    CHECK(trial.mark_staged_externally(true));
    if (scenario == 0) {
      CHECK(!trial.begin_trial(true, 10, 0));
    } else if (scenario == 1) {
      CHECK(!trial.begin_trial(true, UINT64_MAX - 1, 2));
    } else {
      CHECK(trial.begin_trial(true, 10, 50));
      trial.poll(40, true);
      if (scenario == 2) trial.poll(41, false);
      if (scenario == 3) trial.poll(39, true);
      if (scenario == 4) trial.watchdog_reset();
      if (scenario == 5) CHECK(!trial.confirm_health(true, true, true, false, 41));
      if (scenario == 6) CHECK(!trial.confirm_health(true, true, true, true, 60));
    }
    CHECK(trial.state() == State::RollbackRequired);
    CHECK(!trial.confirm_health(true, true, true, true, 42));
  }

  std::cout << "OTA policy checks PASS" << std::endl;
  return 0;
}
