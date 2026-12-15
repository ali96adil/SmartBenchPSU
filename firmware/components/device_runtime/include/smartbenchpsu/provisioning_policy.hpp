#pragma once

#include <cstdint>

namespace smartbenchpsu::provisioning {

constexpr std::uint64_t kMaxProvisioningSessionMs = 10U * 60U * 1000U;

enum class Transport : std::uint8_t { Ble, SetupAccessPoint };
enum class State : std::uint8_t { Disabled, Active, Completed, Expired, Cancelled };

struct StartFacts {
  bool local_pairing_authorized{false};
  bool per_device_secure_material_available{false};
  bool encrypted_credential_store_ready{false};
  bool output_off_confirmed{false};
  bool saved_wifi_usable{false};
};

// Policy only: credentials and proof secrets never enter this type. The
// transport/store implementations remain absent until their security setup is
// qualified for a specific device.
class ProvisioningPolicy final {
 public:
  bool start(Transport transport, const StartFacts& facts,
             std::uint64_t now_ms, std::uint64_t session_timeout_ms);
  bool complete(std::uint64_t now_ms, bool secure_session_authenticated,
                bool network_connection_verified, bool output_off_confirmed);
  void poll(std::uint64_t now_ms, bool output_off_confirmed);
  void cancel();

  State state() const { return state_; }
  Transport transport() const { return transport_; }
  std::uint64_t remaining_ms(std::uint64_t now_ms, bool output_off_confirmed);

 private:
  bool session_live(std::uint64_t now_ms) const;

  State state_{State::Disabled};
  Transport transport_{Transport::Ble};
  std::uint64_t started_at_ms_{0};
  std::uint64_t last_ms_{0};
  std::uint64_t timeout_ms_{0};
};

}  // namespace smartbenchpsu::provisioning
