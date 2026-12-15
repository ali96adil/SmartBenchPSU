#include "ble_setup.hpp"
#include "esp_timer.h"
#include <cstdlib>
#include <cstring>

namespace smartbenchpsu::wifi {
namespace {
void wipe(Profile& p) {
  volatile unsigned char* bytes = p.data();
  for (std::size_t i = 0; i < p.size(); ++i) bytes[i] = 0;
}
bool eligible(Conditions c) {
  return c.off_confirmed && c.security.encrypted_store && c.security.per_device_identity;
}
}  // namespace

bool BleSetup::open(bool local, Conditions c, std::uint64_t timeout,
                    const protocomm_security2_params_t& params) {
  if (pc_ || !local || !eligible(c) || !timeout ||
      timeout > provisioning::kMaxProvisioningSessionMs || timeout > UINT64_MAX - c.now_ms ||
      !params.salt || params.salt_len < 16 || !params.verifier || params.verifier_len != 384)
    return false;
  pc_ = protocomm_new();
  if (!pc_) return false;
  static protocomm_ble_name_uuid_t endpoints[] = {
      {"prov-session", 0xff51}, {"sb-wifi", 0xff52},
      {"proto-ver", 0xff53}, {"sb-status", 0xff54}};
  protocomm_ble_config_t config{};
  constexpr std::uint8_t uuid[] = {
      0x12,0xe1,0x34,0x84,0x29,0xb5,0xbf,0x8b,0xb4,0x46,0xaa,0x82,0x50,0xff,0x53,0x42};
  std::memcpy(config.service_uuid, uuid, sizeof(uuid));
  std::strcpy(config.device_name, "SmartBenchPSU");
  config.nu_lookup = endpoints;
  config.nu_lookup_count = 4;
  int version{};
  std::uint8_t patch{};
  constexpr char info[] = R"({"prov":{"ver":"v1.1","sec_ver":2,"sec_patch_ver":1,"cap":["sb-wifi-v1"]}})";
  // Register the security provider before exposing either characteristic.
  if (protocomm_set_security(pc_, "prov-session", &protocomm_security2, &params) != ESP_OK ||
      protocomm_get_sec_version(pc_, &version, &patch) != ESP_OK || version != 2 || patch != 1 ||
      protocomm_set_version(pc_, "proto-ver", info) != ESP_OK ||
      protocomm_add_endpoint(pc_, "sb-status", status, this) != ESP_OK ||
      protocomm_add_endpoint(pc_, "sb-wifi", receive, this) != ESP_OK ||
      protocomm_ble_start(pc_, &config) != ESP_OK) {
    protocomm_delete(pc_);
    pc_ = nullptr;
    return false;
  }
  last_ = c.now_ms;
  deadline_ = last_ + timeout;
  submitted_ = false;
  state_.store(Slot::Empty);
  reply_.store(0);
  accepting_.store(true);
  return true;
}

esp_err_t BleSetup::receive(std::uint32_t, const std::uint8_t* data, ssize_t size,
                            std::uint8_t** out, ssize_t* length, void* opaque) {
  if (!out || !length) return ESP_FAIL;
  *out = nullptr;
  *length = 0;
  if (!opaque || !data || size < 15 || size > 101 || std::memcmp(data, "SBW1", 4) ||
      data[4] < 1 || data[4] > 32 || data[5] < 8 || data[5] > 63 ||
      size != 6 + data[4] + data[5]) return ESP_FAIL;
  auto& self = *static_cast<BleSetup*>(opaque);
  auto expected = Slot::Empty;
  if (!self.accepting_.load() || !self.state_.compare_exchange_strong(expected, Slot::Writing)) return ESP_FAIL;
  const auto now = static_cast<std::uint64_t>(esp_timer_get_time() / 1000);
  auto& p = self.pending_;
  p = {1, 1, data[4], data[5]};
  std::memcpy(p.data()+4, data+6, data[4]);
  std::memcpy(p.data()+36, data+6+data[4], data[5]);
  if (now >= self.deadline_ || !valid(p) || !(*out = static_cast<std::uint8_t*>(std::malloc(1)))) {
    wipe(p);
    self.state_.store(Slot::Consumed);
    return ESP_FAIL;
  }
  **out = 1;  // Queued only. Connection and persistence have not been verified.
  *length = 1;
  self.reply_.store(1);
  self.state_.store(Slot::Full);
  return ESP_OK;
}

esp_err_t BleSetup::status(std::uint32_t, const std::uint8_t* data, ssize_t size,
                           std::uint8_t** out, ssize_t* length, void* opaque) {
  if (!out || !length || !opaque || !data || size != 1 || *data != 1) return ESP_FAIL;
  auto& self = *static_cast<BleSetup*>(opaque);
  if (!self.accepting_.load() ||
      static_cast<std::uint64_t>(esp_timer_get_time()/1000) >= self.deadline_) return ESP_FAIL;
  *out = static_cast<std::uint8_t*>(std::malloc(1));
  if (!*out) return ESP_FAIL;
  **out = self.reply_.load();
  *length = 1;
  return ESP_OK;
}

bool BleSetup::tick(Setup& setup, network::NetworkOwner& owner, Conditions c) {
  if (!pc_) return false;
  if (!accepting_.load() || !eligible(c) || c.now_ms < last_ || c.now_ms >= deadline_) {
    close(setup);
    return false;
  }
  last_ = c.now_ms;
  if (submitted_) {
    setup.poll(c);
    if (!c.authenticated) {
      close(setup);
      return false;
    }
    if (setup.result() != Result::Testing && reply_.load() == 1)
      reply_.store(setup.result() == Result::Saved ? 2 : 3);
    return true;
  }
  if (state_.load() != Slot::Full) return true;
  state_.store(Slot::Consumed);
  const auto ble = provisioning::Transport::Ble;
  submitted_ = setup.begin(ble, true, c, deadline_ - c.now_ms);
  const bool ok = submitted_ && setup.receive(owner.status().generation, ble, 0,
                                             pending_.data(), pending_.size(), c);
  wipe(pending_);
  if (!ok) close(setup);
  return ok;
}

bool BleSetup::close(Setup& setup) {
  accepting_.store(false);
  if (submitted_) setup.cancel();
  submitted_ = false;
  if (!pc_) return true;
  // The transport must quiesce its callbacks before freeing session data.
  if (protocomm_ble_stop(pc_) != ESP_OK) return false;
  state_.store(Slot::Closed);
  wipe(pending_);
  protocomm_delete(pc_);
  pc_ = nullptr;
  return true;
}
}  // namespace smartbenchpsu::wifi
