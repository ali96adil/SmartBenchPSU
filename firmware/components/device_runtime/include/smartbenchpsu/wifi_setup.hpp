#pragma once

#include "smartbenchpsu/network_owner.hpp"
#include "smartbenchpsu/wifi_profile.hpp"

namespace smartbenchpsu::wifi {

// One authenticated transport session per generation. The adapter supplies
// session facts and the monotonic clock independently of incoming bytes.
struct Conditions {
  network::Security security;
  bool authenticated;
  bool off_confirmed;
  std::uint64_t now_ms;
};

// The adapter must keep the trial in RAM, bind the connection result to its
// generation and atomically preserve the old network on a failed commit.
class TrialPort {
 public:
  virtual ~TrialPort() = default;
  virtual bool try_station(std::uint64_t generation, const Profile& station) = 0;
  virtual bool commit_verified(std::uint64_t generation) = 0;
  virtual bool discard_and_restore(std::uint64_t generation) = 0;
};

enum class Result { Idle, Receiving, Testing, Saved, Cancelled, RestoreFailed };

// Serialized on the NetworkOwner task. The port and owner outlive this object.
class Setup final {
 public:
  Setup(network::NetworkOwner& owner, TrialPort& port) : owner_(owner), port_(port) {}
  ~Setup() { cancel(); }
  Setup(const Setup&) = delete;
  Setup& operator=(const Setup&) = delete;
  bool begin(provisioning::Transport transport, bool local_authorization,
             Conditions conditions, std::uint64_t timeout_ms);
  // Ordered chunks of a decoded station record, not raw Bluetooth frames.
  bool receive(std::uint64_t generation, provisioning::Transport transport,
               std::size_t offset, const unsigned char* bytes, std::size_t size,
               Conditions conditions);
  bool connected(std::uint64_t generation, bool network_verified, Conditions conditions);
  void poll(Conditions conditions);
  void cancel();
  Result result() const { return result_; }

 private:
  void clear();
  network::NetworkOwner& owner_;
  TrialPort& port_;
  Result result_{Result::Idle};
  provisioning::Transport transport_{};
  std::uint64_t generation_{}, trial_start_{};
  Profile record_{};
  std::size_t used_{};
};

}  // namespace smartbenchpsu::wifi
