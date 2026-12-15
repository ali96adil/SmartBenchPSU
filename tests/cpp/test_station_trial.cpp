#include <cassert>
#include <cstdint>
#include <cstring>
#include <iostream>

using wifi_mode_t = int;
enum { ESP_OK, ESP_ERR_WIFI_NOT_CONNECT, WIFI_MODE_STA, WIFI_STORAGE_RAM, WIFI_IF_STA,
       WIFI_AUTH_WPA2_PSK, WIFI_AUTH_WPA3_PSK, WIFI_AUTH_WPA2_WPA3_PSK, WPA3_SAE_PWE_BOTH };
struct wifi_config_t {
  struct { unsigned char ssid[32], password[64]; int sae_pwe_h2e; struct { int authmode; } threshold; } sta;
};
struct wifi_ap_record_t { unsigned char ssid[33]; int authmode; };
struct esp_netif_t {};
struct esp_netif_ip_info_t { struct { std::uint32_t addr; } ip; };
struct ip_event_got_ip_t { esp_netif_t* esp_netif; esp_netif_ip_info_t ip_info; };
static int scenario, writes;
static bool up, ram;
static wifi_config_t config;
int esp_wifi_get_mode(int* m) { *m = scenario == 1 ? 0 : WIFI_MODE_STA; return ESP_OK; }
bool esp_netif_is_netif_up(esp_netif_t*) { return up; }
int esp_wifi_sta_get_ap_info(wifi_ap_record_t* ap) {
  if (!up) return ESP_ERR_WIFI_NOT_CONNECT;
  std::memcpy(ap->ssid,config.sta.ssid,32);
  if (scenario == 5) ap->ssid[1] = 'X';
  ap->authmode = scenario == 6 ? 0 : WIFI_AUTH_WPA3_PSK;
  return ESP_OK;
}
int esp_wifi_set_storage(int v) { ram = v == WIFI_STORAGE_RAM; return scenario == 2 ? -1 : ESP_OK; }
int esp_wifi_get_config(int, wifi_config_t* c) { *c = config; return ESP_OK; }
int esp_wifi_set_config(int, const wifi_config_t* c) {
  assert(ram);
  ++writes;
  if ((scenario == 3 && writes == 1) || (scenario == 10 && writes == 2)) return -1;
  config = *c;
  return ESP_OK;
}
int esp_wifi_connect() { return scenario == 4 ? -1 : ESP_OK; }
int esp_wifi_disconnect() { up = false; return ESP_OK; }
int esp_netif_get_ip_info(esp_netif_t*, esp_netif_ip_info_t* p) {
  p->ip.addr = scenario == 7 ? 2 : 1;
  return ESP_OK;
}
#include "station_trial.cpp"
using namespace smartbenchpsu;
using namespace smartbenchpsu::wifi;
struct Store final : VerifiedStore {
  int saves{};
  bool replace_encrypted(const Profile& p) override {
    assert(valid(p) && p[4] == 'N' && p[36] == 'x');
    ++saves;
    return scenario != 8;
  }
};

int main() {
  for (scenario = 0; scenario <= 12; ++scenario) {
    writes = 0;
    up = scenario == 12;
    ram = false;
    config = {};
    config.sta.ssid[0] = 'O';
    esp_netif_t sta{}, other{};
    Store store;
    StationTrial radio(&sta,store);
    network::NetworkOwner owner;
    Setup setup(owner,radio);
    Conditions c{{true,true},true,true,1};
    owner.start(false,c.security,0);
    const auto ble = provisioning::Transport::Ble;
    assert(setup.begin(ble,true,c,30000));
    const auto id = owner.status().generation;
    Profile p{1,1,1,8,'N'};
    std::memset(p.data()+36,'x',8);
    if (scenario == 11) { p[2] = 32; std::memset(p.data()+4,'N',32); }
    if (setup.receive(id,ble,0,p.data(),p.size(),c)) {
      assert(writes == 1 && !store.saves && !radio.commit_verified(id));
      up = true;
      assert(!radio.got_ip(setup,id-1,{&sta,{{1}}},c));
      assert(!radio.got_ip(setup,id,{&other,{{1}}},c));
      assert(!radio.got_ip(setup,id,{&sta,{{0}}},c));
      if (scenario == 9 || scenario == 10) c.now_ms += 15000;
      const bool saved = radio.got_ip(setup,id,{&sta,{{1}}},c);
      assert(saved == (scenario == 0 || scenario == 11));
      assert(!radio.got_ip(setup,id,{&sta,{{1}}},c));
    }
    if (scenario == 0 || scenario == 11) {
      assert(setup.result() == Result::Saved && store.saves == 1 && up && writes == 1);
      assert(owner.status().phase == network::Phase::Online);
    } else if (scenario == 10) {
      assert(setup.result() == Result::RestoreFailed && !radio.try_station(id+1,p));
    } else {
      assert(setup.result() == Result::Cancelled && config.sta.ssid[0] == 'O');
      assert(store.saves == (scenario == 8 ? 1 : 0));
      assert(writes == ((scenario <= 2 || scenario == 12) ? 0 : 2));
    }
  }
  std::cout << "13 station trial scenarios passed\n";
}
