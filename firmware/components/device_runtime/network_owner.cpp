#include "smartbenchpsu/network_owner.hpp"

namespace smartbenchpsu::network {

void NetworkOwner::stop() {
  pairing_.cancel();
  status_.phase = Phase::Offline;
  status_.attempts = 0;
}

bool NetworkOwner::advance(Security security, std::uint64_t now) {
  if (!security.per_device_identity || !security.encrypted_store || now < last_ ||
      status_.generation == UINT64_MAX) {
    stop();
    return false;
  }
  last_ = now;
  return true;
}

void NetworkOwner::transition(Phase phase, std::uint64_t now) {
  ++status_.generation;
  status_.phase = phase;
  since_ = now;
}

void NetworkOwner::attempt(std::uint64_t now) {
  if (now > UINT64_MAX - kAttemptMs) {
    stop();
    return;
  }
  ++status_.attempts;
  transition(Phase::Connecting, now);
}

void NetworkOwner::start(bool saved_network, Security security, std::uint64_t now) {
  stop();
  if (!advance(security, now)) return;
  if (saved_network) attempt(now);
  else transition(Phase::SetupRequired, now);
}

void NetworkOwner::failed(std::uint64_t now) {
  transition(status_.attempts >= kAttempts ? Phase::SetupRequired : Phase::Backoff, now);
}

void NetworkOwner::poll(Security security, bool off_confirmed, std::uint64_t now) {
  if (!advance(security, now)) return;
  const auto elapsed = now - since_;
  switch (status_.phase) {
    case Phase::Connecting:
      if (elapsed >= kAttemptMs) failed(now);
      break;
    case Phase::Backoff:
      if (elapsed >= 1000U * status_.attempts) attempt(now);
      break;
    case Phase::Pairing:
      pairing_.poll(now, off_confirmed);
      if (pairing_.state() != provisioning::State::Active)
        transition(Phase::SetupRequired, now);
      break;
    default: break;
  }
}

bool NetworkOwner::station_result(std::uint64_t generation, bool network_verified,
                                  Security security, std::uint64_t now) {
  if (!advance(security, now) || status_.phase != Phase::Connecting ||
      generation != status_.generation) return false;
  if (!network_verified || now - since_ >= kAttemptMs) {
    failed(now);
    return false;
  }
  transition(Phase::Online, now);
  return true;
}

bool NetworkOwner::disconnected(std::uint64_t generation, Security security,
                                std::uint64_t now) {
  if (!advance(security, now) || status_.phase != Phase::Online ||
      generation != status_.generation) return false;
  status_.attempts = 0;
  attempt(now);
  return true;
}

bool NetworkOwner::pair(provisioning::Transport transport, bool locally_authorized,
                        Security security, bool off_confirmed, std::uint64_t now,
                        std::uint64_t timeout_ms) {
  if (!advance(security, now) || status_.phase != Phase::SetupRequired) return false;
  const provisioning::StartFacts facts{locally_authorized, security.per_device_identity,
                                       security.encrypted_store, off_confirmed, false};
  if (!pairing_.start(transport, facts, now, timeout_ms)) return false;
  transition(Phase::Pairing, now);
  return true;
}

bool NetworkOwner::finish_pairing(std::uint64_t generation, bool authenticated,
                                  bool network_verified, Security security,
                                  bool off_confirmed, std::uint64_t now) {
  if (!advance(security, now) || status_.phase != Phase::Pairing ||
      generation != status_.generation) return false;
  if (!pairing_.complete(now, authenticated, network_verified, off_confirmed)) {
    if (pairing_.state() != provisioning::State::Active)
      transition(Phase::SetupRequired, now);
    return false;
  }
  status_.attempts = 0;
  transition(Phase::Online, now);
  return true;
}

}  // namespace smartbenchpsu::network
