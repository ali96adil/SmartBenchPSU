#pragma once

#include "smartbenchpsu/provisioning_policy.hpp"

namespace smartbenchpsu::network {

enum class Phase { Offline, Connecting, Backoff, SetupRequired, Pairing, Online };

// Facts from a trusted adapter, never from the peer or a persisted "ready" bit.
struct Security {
  bool per_device_identity{false};
  bool encrypted_store{false};
};

struct Status {
  Phase phase{Phase::Offline};
  std::uint64_t generation{0};
  unsigned attempts{0};
};

// Serialized policy. No credentials, driver calls, output requests or automatic
// network services. An adapter must cancel old work when phase/generation changes.
class NetworkOwner final {
 public:
  static constexpr unsigned kAttempts = 3;
  static constexpr std::uint64_t kAttemptMs = 15000;
  Status status() const { return status_; }
  void stop();
  void start(bool saved_network, Security security, std::uint64_t now);
  void poll(Security security, bool off_confirmed, std::uint64_t now);
  bool station_result(std::uint64_t generation, bool network_verified,
                      Security security, std::uint64_t now);
  bool disconnected(std::uint64_t generation, Security security, std::uint64_t now);
  bool pair(provisioning::Transport transport, bool locally_authorized,
            Security security, bool off_confirmed, std::uint64_t now,
            std::uint64_t timeout_ms);
  bool finish_pairing(std::uint64_t generation, bool authenticated,
                      bool network_verified, Security security,
                      bool off_confirmed, std::uint64_t now);

 private:
  bool advance(Security security, std::uint64_t now);
  void transition(Phase phase, std::uint64_t now);
  void failed(std::uint64_t now);
  void attempt(std::uint64_t now);
  Status status_{};
  provisioning::ProvisioningPolicy pairing_{};
  std::uint64_t since_{0};
  std::uint64_t last_{0};
};

}  // namespace smartbenchpsu::network
