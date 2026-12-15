#pragma once

#include <cstdint>

namespace smartbenchpsu::update {

enum class CandidateDecision : std::uint8_t {
  AcceptForReview,
  RejectSignature,
  RejectDigest,
  RejectTarget,
  RejectVersion,
  RejectLayoutEvidence,
  RejectRecoveryEvidence,
  RejectOutputState,
};

struct CandidateFacts {
  bool signature_verified{false};
  bool digest_verified{false};
  bool target_matches{false};
  bool partition_layout_qualified{false};
  bool recovery_path_qualified{false};
  bool output_off_confirmed{false};
  std::uint32_t installed_version{0U};
  std::uint32_t candidate_version{0U};
};

CandidateDecision assess_candidate(const CandidateFacts& facts);

enum class State : std::uint8_t {
  Idle,
  AcceptedForReview,
  StagedExternally,
  TrialBoot,
  Confirmed,
  RollbackRequired,
};

// Host-testable policy only. It does not verify cryptographic signatures,
// write partitions, reboot, or control output.
class UpdatePolicy final {
 public:
  bool accept(const CandidateFacts& facts);
  bool mark_staged_externally(bool output_off_confirmed);
  bool begin_trial(bool output_off_confirmed, std::uint64_t now_ms,
                   std::uint64_t timeout_ms);
  void poll(std::uint64_t now_ms, bool output_off_confirmed);
  bool confirm_health(bool self_test_passed, bool config_valid,
                      bool runtime_ready, bool output_off_confirmed,
                      std::uint64_t now_ms);
  void watchdog_reset();

  State state() const { return state_; }

 private:
  State state_{State::Idle};
  std::uint64_t trial_start_ms_{0};
  std::uint64_t last_ms_{0};
  std::uint64_t timeout_ms_{0};
};

}  // namespace smartbenchpsu::update
