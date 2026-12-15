#pragma once

#include "smartbenchpsu/wifi_setup.hpp"
#include "protocomm_ble.h"
#include "protocomm_security2.h"
#include <atomic>

namespace smartbenchpsu::wifi {

// One static-lifetime instance, serialized owner and one authenticated client.
// Do not destroy or reuse the instance until close succeeds.
class BleSetup final {
 public:
  bool open(bool locally_authorized, Conditions facts, std::uint64_t timeout,
            const protocomm_security2_params_t& security);
  // Owner calls tick during silence and close on transport disconnect.
  bool tick(Setup& setup, network::NetworkOwner& owner, Conditions facts);
  bool close(Setup& setup);

 private:
  static esp_err_t receive(std::uint32_t session, const std::uint8_t* data, ssize_t size,
                           std::uint8_t** out, ssize_t* length, void* opaque);
  static esp_err_t status(std::uint32_t session, const std::uint8_t* data, ssize_t size,
                          std::uint8_t** out, ssize_t* length, void* opaque);
  std::atomic<unsigned char> reply_{0};
  enum class Slot { Closed, Empty, Writing, Full, Consumed };
  std::atomic<Slot> state_{Slot::Closed};
  std::atomic<bool> accepting_{false};
  Profile pending_{};
  protocomm_t* pc_{};
  std::uint64_t deadline_{}, last_{};
  bool submitted_{};
};

}  // namespace smartbenchpsu::wifi
