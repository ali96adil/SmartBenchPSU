#pragma once

#include "smartbenchpsu/ota_policy.hpp"

namespace smartbenchpsu::update {

enum class Image { Factory, Valid, Pending, Unknown };
enum class Outcome {
  Unchecked, Normal, Testing, Confirmed, RollbackRequested, RecoveryRequired
};

class BootPort {
 public:
  virtual ~BootPort() = default;
  virtual Image running() const = 0;
  virtual bool recovery_available() const = 0;
  virtual bool confirm() = 0;
  virtual bool request_rollback() = 0;
};

struct Health {
  bool self_test_passed{};
  bool config_valid{};
  bool runtime_ready{};
};

// Construct once per boot. Evidence must describe the actual running image,
// reverified against a trusted manifest and the previous accepted version.
class BootTrial final {
 public:
  explicit BootTrial(BootPort& port) : port_(port) {}
  BootTrial(const BootTrial&) = delete;
  BootTrial& operator=(const BootTrial&) = delete;
  static constexpr std::uint64_t kMaxTrialMs = 60000;
  Outcome start(const CandidateFacts& evidence, std::uint64_t now, std::uint64_t timeout);
  Outcome poll(std::uint64_t now, bool off_confirmed);
  Outcome finish(Health health, std::uint64_t now, bool off_confirmed);
  Outcome outcome() const { return outcome_; }

 private:
  Outcome reject(bool off_confirmed);
  BootPort& port_;
  UpdatePolicy policy_;
  Outcome outcome_{Outcome::Unchecked};
};

}  // namespace smartbenchpsu::update
