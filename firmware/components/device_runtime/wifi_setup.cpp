#include "smartbenchpsu/wifi_setup.hpp"

#include <cstring>

namespace smartbenchpsu::wifi {

void Setup::clear() {
  volatile unsigned char* data = record_.data();
  for (std::size_t i = 0; i < record_.size(); ++i) data[i] = 0;
  used_ = 0;
}

bool Setup::begin(provisioning::Transport transport, bool local, Conditions c,
                  std::uint64_t timeout) {
  if (result_ == Result::Receiving || result_ == Result::Testing ||
      result_ == Result::RestoreFailed || !c.authenticated ||
      !owner_.pair(transport, local, c.security, c.off_confirmed, c.now_ms, timeout))
    return false;
  generation_ = owner_.status().generation;
  transport_ = transport;
  result_ = Result::Receiving;
  return true;
}

void Setup::cancel() {
  if (result_ != Result::Receiving && result_ != Result::Testing) return;
  clear();
  const auto status = owner_.status();
  if (status.generation == generation_ && status.phase == network::Phase::Pairing)
    owner_.stop();
  const bool restored = result_ != Result::Testing || port_.discard_and_restore(generation_);
  result_ = restored ? Result::Cancelled : Result::RestoreFailed;
  if (!restored) owner_.stop();
}

void Setup::poll(Conditions c) {
  if (result_ != Result::Receiving && result_ != Result::Testing) return;
  owner_.poll(c.security, c.off_confirmed, c.now_ms);
  const auto status = owner_.status();
  if (!c.authenticated || status.phase != network::Phase::Pairing ||
      status.generation != generation_ ||
      (result_ == Result::Testing && c.now_ms - trial_start_ >= network::NetworkOwner::kAttemptMs))
    cancel();
}

bool Setup::receive(std::uint64_t generation, provisioning::Transport transport,
                    std::size_t offset, const unsigned char* data, std::size_t size,
                    Conditions c) {
  if (generation != generation_ || transport != transport_) return false;
  poll(c);
  if (result_ != Result::Receiving) return false;
  if (!data || !size || offset != used_ || size > record_.size() - used_) {
    cancel();
    return false;
  }
  std::memcpy(record_.data() + used_, data, size);
  used_ += size;
  if (used_ < record_.size()) return true;
  if (!valid(record_) || record_[1] != 1) {
    cancel();
    return false;
  }
  result_ = Result::Testing;
  trial_start_ = c.now_ms;
  const bool started = port_.try_station(generation_, record_);
  clear();
  if (!started) cancel();
  return started;
}

bool Setup::connected(std::uint64_t generation, bool verified, Conditions c) {
  if (generation != generation_) return false;
  poll(c);
  if (result_ != Result::Testing) return false;
  if (!verified || !port_.commit_verified(generation_)) {
    cancel();
    return false;
  }
  // Same serialized owner, generation, facts and time just checked by poll.
  result_ = Result::Saved;
  return owner_.finish_pairing(generation_, c.authenticated, verified,
                               c.security, c.off_confirmed, c.now_ms);
}

}  // namespace smartbenchpsu::wifi
