#include "smartbenchpsu/ota_stage.hpp"

namespace smartbenchpsu::update {

void Staging::cancel() {
  if (state_ == Transfer::Writing || state_ == Transfer::Verified)
    state_ = port_.abandon_inactive() ? Transfer::Aborted : Transfer::RecoveryRequired;
}

bool Staging::begin(const CandidateFacts& facts, const Digest& digest, std::size_t length,
                    std::uint64_t now, std::uint64_t timeout) {
  if (state_ != Transfer::Idle || length == 0 || digest == Digest{} || timeout == 0 ||
      timeout > UINT64_MAX - now ||
      assess_candidate(facts) != CandidateDecision::AcceptForReview)
    return false;
  digest_ = digest;
  version_ = facts.candidate_version;
  total_ = length;
  last_ = now;
  deadline_ = now + timeout;
  state_ = Transfer::Writing;
  if (!port_.begin_inactive(length)) cancel();
  return state_ == Transfer::Writing;
}

void Staging::poll(std::uint64_t now, bool off) {
  if (!off || now < last_ || now >= deadline_) cancel();
  last_ = now;
}

bool Staging::write(std::size_t offset, const std::uint8_t* data, std::size_t size,
                    std::uint64_t now, bool off) {
  poll(now, off);
  if (state_ != Transfer::Writing) {
    cancel();
    return false;
  }
  if (!data || !size || offset != written_ || size > total_ - written_ ||
      !port_.append(data, size)) {
    cancel();
    return false;
  }
  written_ += size;
  if (written_ == total_) {
    if (!port_.verify_inactive(digest_, total_, version_)) {
      cancel();
      return false;
    }
    state_ = Transfer::Verified;
  }
  return true;
}

bool Staging::select(std::uint64_t now, bool off) {
  poll(now, off);
  if (state_ != Transfer::Verified) {
    cancel();
    return false;
  }
  // Selection failure is ambiguous. Do not erase a possibly selected image.
  state_ = port_.select_verified() ? Transfer::Selected : Transfer::RecoveryRequired;
  return state_ == Transfer::Selected;
}

}  // namespace smartbenchpsu::update
