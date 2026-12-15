#include "ble_setup.hpp"
#include <cassert>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <fstream>
#include <vector>

using namespace smartbenchpsu;
using namespace smartbenchpsu::wifi;
static Handler callback, status_callback;
static void* context;
static int failure, deletes;
static std::int64_t clock_ms;
static bool secure;
std::int64_t esp_timer_get_time() { return clock_ms*1000; }
protocomm_t* protocomm_new() { secure = false; return new protocomm_t; }
void protocomm_delete(protocomm_t* pc) { ++deletes; delete pc; }
int protocomm_set_security(protocomm_t*,const char* name,const int* version,const void*) {
  assert(*version == 2 && !std::strcmp(name,"prov-session"));
  secure = failure != 1;
  return secure ? ESP_OK : ESP_FAIL;
}
int protocomm_get_sec_version(protocomm_t*, int* v, std::uint8_t* p) {
  *v = 2;
  *p = failure == 6 ? 0 : 1;
  return ESP_OK;
}
int protocomm_set_version(protocomm_t*, const char* name, const char* info) {
  assert(!std::strcmp(name, "proto-ver") && std::strstr(info, "sb-wifi-v1"));
  return ESP_OK;
}
int protocomm_add_endpoint(protocomm_t*,const char* name,Handler fn,void* arg) {
  if (!std::strcmp(name, "sb-status")) { status_callback = fn; return ESP_OK; }
  assert(secure && !std::strcmp(name,"sb-wifi"));
  callback = fn;
  context = arg;
  return failure == 2 ? ESP_FAIL : ESP_OK;
}
int protocomm_ble_start(protocomm_t*,const protocomm_ble_config_t* config) {
  assert(secure && config->nu_lookup_count == 4 && config->nu_lookup[1].uuid == 0xff52);
  return failure == 3 ? ESP_FAIL : ESP_OK;
}
int protocomm_ble_stop(protocomm_t*) { return failure == 4 ? ESP_FAIL : ESP_OK; }

struct Radio final : TrialPort {
  unsigned trials{}, restores{}, commits{};
  bool try_station(std::uint64_t, const Profile& p) override {
    ++trials;
    if (p[2] == 8)
      return valid(p) && !std::memcmp(&p[4],"بيتي",8) && !std::memcmp(&p[36],"12345678",8);
    return valid(p) && p[2] == 1 && p[4] == 'X' && p[3] == 8;
  }
  bool commit_verified(std::uint64_t) override { ++commits; return true; }
  bool discard_and_restore(std::uint64_t) override { ++restores; return true; }
};
bool send(ssize_t size = 15) {
  const std::uint8_t data[15]{'S','B','W','1',1,8,'X','a','b','c','d','e','f','g','h'};
  std::uint8_t* out = nullptr;
  ssize_t length = 0;
  const int result = callback(1,data,size,&out,&length,context);
  if (result == ESP_OK) assert(length == 1 && *out == 1);
  else assert(length == 0 && !out);
  std::free(out);
  return result == ESP_OK;
}
int main(int argc, char** argv) {
  const char salt[16]{}, verifier[384]{};
  protocomm_security2_params_t srp{salt,16,verifier,384};
  const Conditions c{{true,true},true,true,1};
  BleSetup ble;
  assert(!ble.open(false,c,100,srp));
  assert(!ble.open(true,c,100,{}));
  assert(!ble.open(true,{},100,srp));
  for (failure=1; failure<=3; ++failure) assert(!ble.open(true,c,100,srp));
  failure = 6;
  assert(!ble.open(true,c,100,srp));
  assert(deletes == 4);
  failure = 0;
  for (int i = 0; i < 6; ++i) {
    Radio radio;
    network::NetworkOwner owner;
    owner.start(false,c.security,0);
    Setup setup(owner,radio);
    assert(ble.open(true,c,100,srp));
    assert(!ble.open(true,c,100,srp));
    clock_ms = i == 1 ? 101 : 2;
    assert(!send(-1) && !send(14) && !send(16));
    assert(send() == (i != 1));
    assert(!send());
    auto now = c;
    now.now_ms = clock_ms;
    if (i == 2) now.authenticated = false;
    if (i == 3) now.off_confirmed = false;
    if (i == 4) {
      failure = 4;
      assert(!ble.close(setup) && !send() && !ble.tick(setup,owner,now));
      failure = 0;
    } else if (i == 0 || i == 5) {
      assert(ble.tick(setup,owner,now) && radio.trials == 1 && !radio.commits);
      if (i == 0) {
        assert(setup.connected(owner.status().generation,true,now));
        assert(ble.tick(setup,owner,now));
        std::uint8_t op = 1;
        std::uint8_t* out = nullptr;
        ssize_t size = 0;
        assert(status_callback(1,&op,1,&out,&size,context) == ESP_OK);
        assert(size == 1 && *out == 2);
        std::free(out);
      }
    } else assert(!ble.tick(setup,owner,now));
    assert(ble.close(setup));
    assert(radio.commits == (i == 0 ? 1U : 0U));
    assert(radio.restores == (i == 5 ? 1U : 0U));
    if (i != 0 && i != 5) assert(!radio.trials);
  }
  assert(deletes == 10);
  if (argc == 2) {
    std::ifstream input(argv[1],std::ios::binary);
    const std::vector<std::uint8_t> wire{std::istreambuf_iterator<char>(input), {}};
    assert(wire.size() == 22);
    Radio radio;
    network::NetworkOwner owner;
    owner.start(false,c.security,0);
    Setup setup(owner,radio);
    assert(ble.open(true,c,100,srp));
    std::uint8_t* out = nullptr;
    ssize_t size = 0;
    assert(callback(1,wire.data(),wire.size(),&out,&size,context) == ESP_OK);
    std::free(out);
    assert(ble.tick(setup,owner,c) && radio.trials == 1);
    assert(ble.close(setup));
  }
  std::cout << "BLE credentials passed through simulated transport to Wi-Fi trial\n";
}
