// Exercise the real task loop against synchronous host substitutes. No sockets.
#include "home.hpp"
#include <cassert>
#include <cstring>
#include <map>
#include <string>

using namespace smartbenchpsu;
using namespace std::string_view_literals;

using esp_err_t = int;
using esp_event_base_t = int;
using nvs_handle_t = int;
using httpd_handle_t = void*;
enum { ESP_OK = 0, ESP_FAIL = -1, NVS_READONLY = 1, HTTP_GET, WIFI_MODE_AP,
       WIFI_MODE_STA, WIFI_IF_AP, WIFI_IF_STA, WIFI_AUTH_WPA2_PSK,
       WIFI_STORAGE_RAM, WPA3_SAE_PWE_BOTH, WIFI_EVENT, IP_EVENT,
       IP_EVENT_STA_GOT_IP, IP_EVENT_STA_LOST_IP, WIFI_EVENT_STA_DISCONNECTED,
       ESP_EVENT_ANY_ID, pdPASS };
static std::map<std::string, unsigned> events;
void log_event(const char* component, const char* format, unsigned long long, const char* name) {
  assert(component == "home"sv && format == "SB1 %llu %s"sv);
  ++events[name];
}
#define ESP_LOGI(tag,msg,...) log_event(tag,msg,__VA_ARGS__)
#define ESP_LOGW(tag,msg) ((void)(tag))
#define HTTPD_DEFAULT_CONFIG() {}
#define WIFI_INIT_CONFIG_DEFAULT() {}
#define pdMS_TO_TICKS(ms) (ms)

struct wifi_init_config_t { int nvs_enable; };
struct wifi_config_t {
  struct { unsigned char ssid[32], password[64]; int ssid_len, authmode, max_connection; } ap;
  struct { unsigned char ssid[32], password[64]; int sae_pwe_h2e; struct { int authmode; } threshold; } sta;
};
struct httpd_config_t { int max_open_sockets, recv_wait_timeout, send_wait_timeout; bool lru_purge_enable; };
struct httpd_req_t { int method; const char* uri; size_t content_len; };
struct httpd_uri_t { const char* uri; int method; int (*handler)(httpd_req_t*); };

static home::Profile record{}, fallback{};
static size_t primary_size = 100, fallback_size = 100;
static int mode, ticks, attempts, servers, stops, radio_stops;
static bool fail_register;
enum class Failure { None, Interface, Mode, Config, Start, Stop };
static Failure failure;
static int ap_starts;
bool fail_once(Failure kind) {
  if (failure != kind) return false;
  failure = Failure::None;
  return true;
}
static std::map<std::string,httpd_uri_t> routes;
static std::string response;
static void (*on_event)(void*,int,int32_t,void*);
static void (*step)();

int nvs_open(const char* name, int flags, int*) {
  assert(name == "sb_home"sv && flags == NVS_READONLY);
  return ESP_OK;
}
int nvs_get_blob(int, const char* key, void* data, size_t* length) {
  const bool alt = key == "fallback_v1"sv;
  assert(alt || key == "wifi_v1"sv);
  if (alt && !fallback[0]) return ESP_FAIL;
  const size_t capacity = *length;
  *length = alt ? fallback_size : primary_size;
  if (*length > capacity) return ESP_FAIL;
  std::memcpy(data, (alt ? fallback : record).data(), *length);
  return ESP_OK;
}
void nvs_close(int) {}
int esp_netif_set_hostname(int*,const char* name) {
  assert(name == "smartbenchpsu"sv);
  return ESP_OK;
}
int64_t esp_timer_get_time() { return static_cast<int64_t>(ticks)*1000000; }
uint32_t esp_get_free_heap_size() { return 128*1024; }
uint32_t esp_get_minimum_free_heap_size() { return 64*1024; }
int esp_netif_init() { return ESP_OK; }
int esp_event_loop_create_default() { return ESP_OK; }
int* esp_netif_create_default_wifi_sta() { return &mode; }
int* esp_netif_create_default_wifi_ap() { return fail_once(Failure::Interface) ? nullptr : &mode; }
int esp_wifi_init(wifi_init_config_t* init) { assert(!init->nvs_enable); return ESP_OK; }
int esp_wifi_set_storage(int storage) { assert(storage == WIFI_STORAGE_RAM); return ESP_OK; }
int esp_wifi_set_mode(int value) {
  if (fail_once(Failure::Mode)) return ESP_FAIL;
  mode = value;
  return ESP_OK;
}
int esp_wifi_set_config(int iface, wifi_config_t* c) {
  if (fail_once(Failure::Config)) return ESP_FAIL;
  if (mode == WIFI_MODE_AP) {
    assert(iface == WIFI_IF_AP && c->ap.authmode == WIFI_AUTH_WPA2_PSK);
    assert(c->ap.max_connection == 1 && c->ap.ssid_len == 1);
    assert(c->ap.password[15] && !c->ap.password[16]);
  } else {
    assert(iface == WIFI_IF_STA && c->sta.threshold.authmode == WIFI_AUTH_WPA2_PSK);
    assert(c->sta.ssid[0] == 'X' && c->sta.password[15]);
  }
  return ESP_OK;
}
int esp_event_handler_register(int, int, decltype(on_event) fn, void*) {
  on_event = fn;
  return ESP_OK;
}
int esp_wifi_start() {
  if (fail_once(Failure::Start)) return ESP_FAIL;
  if (mode == WIFI_MODE_AP) ++ap_starts;
  return ESP_OK;
}
int esp_wifi_connect() { ++attempts; return ESP_OK; }
int esp_wifi_stop() { ++radio_stops; return fail_once(Failure::Stop) ? ESP_FAIL : ESP_OK; }
void esp_wifi_deinit() {}
int httpd_start(void** server, httpd_config_t* cfg) {
  assert(cfg->max_open_sockets == 3);
  *server = &servers;
  ++servers;
  return ESP_OK;
}
static bool refuse_stop;
int httpd_stop(void*) {
  ++stops;
  if (refuse_stop) return ESP_FAIL;
  routes.clear();
  return ESP_OK;
}
int httpd_register_uri_handler(void*, httpd_uri_t* r) {
  assert(r->method == HTTP_GET);
  if (fail_register && routes.size() == 2) return ESP_FAIL;
  routes.emplace(r->uri, *r);
  return ESP_OK;
}
int httpd_resp_send_404(httpd_req_t*) { return 404; }
int httpd_resp_set_type(httpd_req_t*,const char*) { return ESP_OK; }
int httpd_resp_set_hdr(httpd_req_t*,const char*,const char*) { return ESP_OK; }
int httpd_resp_send(httpd_req_t*,const char* bytes,size_t size) {
  response.assign(bytes, size);
  return ESP_OK;
}
diagnostics::Asset diagnostics::lookup(std::string_view path) { return {"text/plain",path}; }
int xTaskCreate(void (*fn)(void*),const char*,int,void*,int,void*) {
  fn(nullptr);
  return pdPASS;
}
void vTaskDelete(void*) {}
void vTaskDelay(int ms) {
  assert(ms == 1000 && ++ticks < 800);
  step();
}

#include "home.cpp"

static int get_status() {
  auto handler = routes.at("/api/v1/diagnostics");
  httpd_req_t request{HTTP_GET, handler.uri, 0};
  return handler.handler(&request);
}

static void check_generated_profiles() {
  for (auto* blob : {&record, &fallback}) {
    assert(std::fread(blob->data(), 1, blob->size(), stdin) == blob->size());
  }
  assert(std::fgetc(stdin) == EOF);
  wifi_config_t config{};
  bool ap = false;
  assert(home::load(config, false, ap) && !ap);
  assert(std::memcmp(config.sta.ssid, &record[4], 32) == 0);
  assert(std::memcmp(config.sta.password, &record[36], 64) == 0);
  config = {};
  assert(home::load(config, true, ap) && ap);
  assert(config.ap.ssid_len == 2 && std::memcmp(config.ap.ssid, "AP", 2) == 0);
  assert(std::memcmp(config.ap.password, &fallback[36], 64) == 0);
  for (size_t size : {0u, 99u, 101u}) {
    primary_size = size;
    assert(!home::load(config, false, ap));
    assert(!home::load(config, true, ap));
    primary_size = record.size();
    fallback_size = size;
    assert(!home::load(config, true, ap));
    assert(home::load(config, false, ap) && !ap);
    fallback_size = fallback.size();
  }
  record = {};
  fallback = {};
}

int main() {
  check_generated_profiles();
  runtime::Snapshot locked{};
  locked.booted = true;
  locked.state = SafetyState::FaultLatched;
  home::start(locked);
  assert(!mode && !servers);
  record[0] = record[1] = record[2] = 1;
  record[3] = 16;
  record[4] = 'X';
  std::memset(record.data()+36, 'z', 16);
  step = [] {
    if (ticks == 105) assert(attempts == 3 && routes.empty());
    if (ticks == 106) {
      assert(attempts == 4 && routes.empty());
      on_event(nullptr, IP_EVENT, IP_EVENT_STA_GOT_IP, nullptr);
    }
    if (ticks == 107) {
      assert(routes.size() == 7 && get_status() == ESP_OK);
      assert(response.find("station") != std::string::npos);
      assert(response.find("\"uptime_s\":107,") != std::string::npos);
      assert(response.find("\"free_heap_bytes\":131072") != std::string::npos);
      assert(response.find("\"min_heap_bytes\":65536") != std::string::npos);
      auto query=[](const char* path) {
        httpd_req_t req{HTTP_GET,path,0};
        return home::serve(&req);
      };
      assert(query("/api/v1/preflight")==ESP_OK);
      assert(response.find(R"("mqtt":"disabled")")!=std::string::npos);
      assert(response.find(R"("independent_cutoff":null)")!=std::string::npos);
      assert(query("/api/v1/scpi?cmd=*IDN%3F")==ESP_OK && response.find("Development")!=std::string::npos);
      assert(query("/api/v1/scpi?cmd=SYST%3ASTAT%3F")==ESP_OK && response=="UNAVAILABLE\n");
      assert(query("/api/v1/scpi?cmd=OUTP%20ON")==404);
      assert(query("/api/v1/scpi?cmd=SYST%3ASTAT%3F&cmd=OUTP")==404);
      on_event(nullptr, WIFI_EVENT, WIFI_EVENT_STA_DISCONNECTED, nullptr);
      assert(get_status() == ESP_FAIL);
    }
    if (ticks == 108) {
      assert(routes.empty() && stops == 1);
      on_event(nullptr, IP_EVENT, IP_EVENT_STA_GOT_IP, nullptr);
    }
    if (ticks == 109) {
      assert(servers == 2 && get_status() == ESP_OK);
      home::supervise({});
      assert(get_status() == ESP_FAIL);
    }
  };
  home::start(locked);
  assert(ticks == 109 && stops == 2 && radio_stops == 1);
  ticks = 0;
  record[1] = 2;
  step = [] {
    assert(mode == WIFI_MODE_AP && get_status() == ESP_OK);
    assert(response.find(R"("fallback_remaining_s":null)") != std::string::npos);
    assert(response.find("private_ap") != std::string::npos);
    assert(routes.count("/api/v1/output") == 0 && routes.size() == 7);
    home::supervise({});
  };
  home::start(locked);
  assert(ticks == 1 && stops == 3 && radio_stops == 2);
  ticks = 0;
  fail_register = true;
  step = [] {
    if (ticks <= 15) assert(routes.empty() && stops == 4);
    if (ticks == 2) fail_register = false;
    if (ticks == 16) {
      assert(get_status() == ESP_OK);
      home::supervise({});
    }
  };
  home::start(locked);
  assert(ticks == 16 && stops == 5 && routes.empty() && radio_stops == 3);

  fail_register = false;
  fallback = record;
  fallback[4] = 'Y';
  record[1] = 1;
  ticks = attempts = 0;
  step = [] {
    // Matching primary and fallback secrets must never start an AP.
    if (ticks == 50) {
      assert(mode == WIFI_MODE_STA && routes.empty());
      home::supervise({});
    }
  };
  home::start(locked);
  ticks = attempts = 0;
  std::memset(fallback.data()+36, 'b', 16);
  step = [] {
    if (ticks == 45) assert(mode == WIFI_MODE_STA && attempts == 3);
    if (ticks == 46) {
      assert(mode == WIFI_MODE_AP && routes.size() == 7);
      on_event(nullptr, WIFI_EVENT, WIFI_EVENT_STA_DISCONNECTED, nullptr);
      assert(get_status() == ESP_OK && response.find("private_ap") != std::string::npos);
    }
    if (ticks == 46) assert(response.find(R"("fallback_remaining_s":599)") != std::string::npos);
    if (ticks == 644) {
      assert(get_status() == ESP_OK);
      assert(response.find(R"("fallback_remaining_s":1,)") != std::string::npos);
    }
    if (ticks == 645) assert(mode == WIFI_MODE_AP && get_status() == ESP_FAIL);
    if (ticks == 646) assert(mode == WIFI_MODE_STA && routes.empty());
    if (ticks == 700) {
      assert(mode == WIFI_MODE_STA && routes.empty());
      on_event(nullptr, IP_EVENT, IP_EVENT_STA_GOT_IP, nullptr);
    }
    if (ticks == 701) {
      assert(get_status() == ESP_OK && response.find("station") != std::string::npos);
      home::supervise({});
    }
  };
  home::start(locked);
  assert(ticks == 701 && routes.empty());

  // Failed AP transitions must recover station mode without another window.
  static Failure inject;
  for (auto kind : {Failure::Interface, Failure::Mode, Failure::Config, Failure::Start,
                    Failure::Stop}) {
    inject = kind;
    ticks = attempts = ap_starts = 0;
    step = [] {
      if (ticks == 45) failure = inject;
      if (ticks == 46) assert(mode == WIFI_MODE_STA && attempts == 4);
      if (ticks == 95) {
        assert(!ap_starts && routes.empty());
        on_event(nullptr, IP_EVENT, IP_EVENT_STA_GOT_IP, nullptr);
      }
      if (ticks == 96) {
        assert(get_status() == ESP_OK && response.find("station_restarts") != std::string::npos);
        home::supervise({});
      }
    };
    home::start(locked);
    assert(ticks == (kind == Failure::Stop ? 45 : 96));
    assert(routes.empty() && !ap_starts && failure == Failure::None);
  }

  // Shut down AP first, even when the station record cannot be reloaded.
  for (auto kind : {Failure::Mode, Failure::Config, Failure::Start, Failure::None}) {
    inject = kind;
    ticks = attempts = ap_starts = 0;
    step = [] {
      if (ticks == 645) {
        failure = inject;
        if (inject == Failure::None) primary_size = 99;
      }
      if (ticks >= 646 && ticks <= 660) {
        assert(routes.empty() && attempts == 3 && ap_starts == 1);
        on_event(nullptr, IP_EVENT, IP_EVENT_STA_GOT_IP, nullptr);
        assert(!home::online());
        primary_size = record.size();
      }
      if (ticks == 661) {
        assert(attempts == 4 && routes.empty() && mode == WIFI_MODE_STA);
        on_event(nullptr, IP_EVENT, IP_EVENT_STA_GOT_IP, nullptr);
      }
      if (ticks == 662) {
        assert(get_status() == ESP_OK && response.find("station") != std::string::npos);
        home::supervise({});
      }
    };
    home::start(locked);
    assert(ticks == 662 && routes.empty() && ap_starts == 1);
  }
  ticks = attempts = 0;
  step = [] {
    if (ticks == 645) failure = Failure::Start;
    if (ticks == 647) home::supervise({});
  };
  home::start(locked);
  assert(ticks == 647 && routes.empty() && attempts == 3);

  ticks = 0;
  const int before = servers;
  step = [] {
    assert(ticks <= 2);
    if (ticks == 1) on_event(nullptr, IP_EVENT, IP_EVENT_STA_GOT_IP, nullptr);
    if (ticks == 2) {
      assert(get_status() == ESP_OK);
      refuse_stop = true;
      on_event(nullptr, WIFI_EVENT, WIFI_EVENT_STA_DISCONNECTED, nullptr);
    }
  };
  home::start(locked);
  assert(ticks == 2 && servers == before + 1 && get_status() == ESP_FAIL);

  // Even an incomplete listener whose teardown failed cannot serve data.
  routes.clear();
  ticks = 0;
  record[1] = 2;
  fail_register = true;
  home::start(locked);
  assert(ticks == 0 && routes.size() == 2 && !home::serving.load());
  httpd_req_t page{HTTP_GET, "/", 0};
  assert(routes.at("/").handler(&page) == ESP_FAIL);
  assert(events["profile_unavailable"] == 1 && events["http_retry"] == 1);
  assert(events["fallback_failed"] == 4 && events["station_retry"] == 5);
  assert(events["station_restart"] == 9 && events["service_failed"] == 3);
}
