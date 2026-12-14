#include "smartbenchpsu/provisioning_policy.hpp"

namespace smartbenchpsu::provisioning {

bool ProvisioningPolicy::start(Transport transport, const StartFacts& facts,
                               std::uint64_t now_ms,
                               std::uint64_t session_timeout_ms) {
  if (state_ == State::Active || !facts.local_pairing_authorized ||
      !facts.per_device_secure_material_available ||
      !facts.encrypted_credential_store_ready || !facts.output_off_confirmed ||
      session_timeout_ms == 0U || session_timeout_ms > UINT64_MAX - now_ms ||
      session_timeout_ms > kMaxProvisioningSessionMs ||
      (transport == Transport::SetupAccessPoint && facts.saved_wifi_usable) ||
      (transport != Transport::Ble &&
       transport != Transport::SetupAccessPoint)) {
    return false;
  }
  transport_ = transport;
  started_at_ms_ = last_ms_ = now_ms;
  timeout_ms_ = session_timeout_ms;
  state_ = State::Active;
  return true;
}

bool ProvisioningPolicy::complete(std::uint64_t now_ms,
                                  bool secure_session_authenticated,
                                  bool network_connection_verified,
                                  bool output_off_confirmed) {
  poll(now_ms, output_off_confirmed);
  if (state_ != State::Active || !secure_session_authenticated ||
      !network_connection_verified) {
    return false;
  }
  state_ = State::Completed;
  return true;
}

void ProvisioningPolicy::poll(std::uint64_t now_ms, bool output_off_confirmed) {
  if (!output_off_confirmed) {
    cancel();
    return;
  }
  if (state_ == State::Active && !session_live(now_ms)) {
    state_ = State::Expired;
  } else if (state_ == State::Active) {
    last_ms_ = now_ms;
  }
}

void ProvisioningPolicy::cancel() {
  if (state_ == State::Active) {
    state_ = State::Cancelled;
  }
}

std::uint64_t ProvisioningPolicy::remaining_ms(std::uint64_t now_ms,
                                               bool output_off_confirmed) {
  poll(now_ms, output_off_confirmed);
  if (!session_live(now_ms)) {
    return 0U;
  }
  return timeout_ms_ - (now_ms - started_at_ms_);
}

bool ProvisioningPolicy::session_live(std::uint64_t now_ms) const {
  return state_ == State::Active && now_ms >= last_ms_ &&
         now_ms - started_at_ms_ < timeout_ms_;
}

}  // namespace smartbenchpsu::provisioning
