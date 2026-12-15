#pragma once

#include "smartbenchpsu/wifi_setup.hpp"
#include "esp_wifi.h"
#include "esp_netif.h"

namespace smartbenchpsu::wifi {

// Must preserve the old profile on failure. Supplied by the qualified board
// owner, never by the client or the read-only home dashboard.
struct VerifiedStore {
  virtual ~VerifiedStore() = default;
  virtual bool replace_encrypted(const Profile&) = 0;
};

// Exclusive, running STA driver in idle state with reconnect disabled.
// The owner must drain previous events before opening a new trial.
class StationTrial final : public TrialPort {
 public:
  StationTrial(esp_netif_t* sta, VerifiedStore& store) : sta_(sta), store_(store) {}
  StationTrial(const StationTrial&) = delete;
  StationTrial& operator=(const StationTrial&) = delete;
  ~StationTrial() override;
  bool try_station(std::uint64_t generation, const Profile&) override;
  bool commit_verified(std::uint64_t generation) override;
  bool discard_and_restore(std::uint64_t generation) override;
  // Called on the owner task with a trial-tagged GOT_IP event.
  bool got_ip(Setup&, std::uint64_t generation, const ip_event_got_ip_t&, Conditions);

 private:
  void clear();
  esp_netif_t* sta_;
  VerifiedStore& store_;
  wifi_config_t previous_{};
  Profile pending_{};
  std::uint64_t generation_{};
  std::uint32_t ip_{};
  bool changed_{}, blocked_{};
};

}  // namespace smartbenchpsu::wifi
