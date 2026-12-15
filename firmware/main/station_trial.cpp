#include "station_trial.hpp"
#include <cstring>

namespace smartbenchpsu::wifi {
namespace {
template <typename T> void wipe(T& value) {
  auto* p = reinterpret_cast<volatile unsigned char*>(&value);
  for (std::size_t i = 0; i < sizeof(value); ++i) p[i] = 0;
}
}  // namespace

StationTrial::~StationTrial() {
  if (generation_) discard_and_restore(generation_);
  clear();
}

void StationTrial::clear() {
  wipe(previous_);
  wipe(pending_);
  changed_ = false;
  generation_ = ip_ = 0;
}

bool StationTrial::try_station(std::uint64_t id, const Profile& p) {
  if (blocked_ || generation_ || !id || !sta_ || !valid(p) || p[1] != 1) return false;
  generation_ = id;
  wifi_mode_t mode{};
  wifi_ap_record_t ap{};
  if (esp_wifi_get_mode(&mode) != ESP_OK || mode != WIFI_MODE_STA ||
      esp_netif_is_netif_up(sta_) || esp_wifi_sta_get_ap_info(&ap) != ESP_ERR_WIFI_NOT_CONNECT ||
      esp_wifi_set_storage(WIFI_STORAGE_RAM) != ESP_OK ||
      esp_wifi_get_config(WIFI_IF_STA, &previous_) != ESP_OK) return false;
  pending_ = p;
  wifi_config_t config{};
  std::memcpy(config.sta.ssid, p.data()+4, p[2]);
  std::memcpy(config.sta.password, p.data()+36, p[3]);
  config.sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;
  config.sta.sae_pwe_h2e = WPA3_SAE_PWE_BOTH;
  changed_ = true;
  const auto result = esp_wifi_set_config(WIFI_IF_STA, &config);
  wipe(config);
  return result == ESP_OK && esp_wifi_connect() == ESP_OK;
}

bool StationTrial::got_ip(Setup& setup, std::uint64_t id, const ip_event_got_ip_t& event,
                          Conditions c) {
  if (!changed_ || generation_ != id || event.esp_netif != sta_ || !event.ip_info.ip.addr)
    return false;
  ip_ = event.ip_info.ip.addr;
  const bool saved = setup.connected(id, true, c);
  ip_ = 0;
  return saved;
}

bool StationTrial::commit_verified(std::uint64_t id) {
  wifi_ap_record_t ap{};
  esp_netif_ip_info_t current{};
  if (!changed_ || generation_ != id || !ip_ || !esp_netif_is_netif_up(sta_) ||
      esp_netif_get_ip_info(sta_, &current) != ESP_OK || current.ip.addr != ip_ ||
      esp_wifi_sta_get_ap_info(&ap) != ESP_OK ||
      (ap.authmode != WIFI_AUTH_WPA2_PSK && ap.authmode != WIFI_AUTH_WPA3_PSK &&
       ap.authmode != WIFI_AUTH_WPA2_WPA3_PSK) ||
      std::memcmp(ap.ssid, pending_.data()+4, pending_[2]) || ap.ssid[pending_[2]] ||
      !store_.replace_encrypted(pending_)) return false;
  clear();
  return true;
}

bool StationTrial::discard_and_restore(std::uint64_t id) {
  if (!generation_) return !blocked_;
  if (generation_ != id) return false;
  if (changed_) {
    const auto err = esp_wifi_disconnect();
    const auto restored = esp_wifi_set_config(WIFI_IF_STA, &previous_);
    blocked_ = (err != ESP_OK && err != ESP_ERR_WIFI_NOT_CONNECT) || restored != ESP_OK;
  }
  clear();
  return !blocked_;
}
}  // namespace smartbenchpsu::wifi
