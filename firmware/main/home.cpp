#include "home.hpp"
#ifdef ESP_PLATFORM
#include "sdkconfig.h"
#endif
#ifdef CONFIG_SB_DIRECT_MQTT
#include "direct_mqtt.hpp"
#include "mqtt_settings.hpp"
#endif

#include <atomic>
#include <cstring>

#include "esp_event.h"
#include "esp_timer.h"
#include "esp_system.h"
#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs.h"

namespace smartbenchpsu::home {
namespace {
BootInfo boot_info{};  // Set once before the server task starts.
constexpr char tag[] = "home";
// Emit only fixed event names. Never forward driver text or profile fields.
void report(const char* event_name) {
  ESP_LOGI(tag, "SB1 %llu %s", static_cast<unsigned long long>(esp_timer_get_time() / 1000),
           event_name);
}
std::atomic<bool> permitted{false};
enum class Link { Down, Connecting, Station, AccessPoint };
std::atomic<Link> link{Link::Down};
std::atomic<unsigned> station_restarts{0};
std::atomic<bool> serving{false};
bool online() {
  const auto state = link.load();
  return state == Link::Station || state == Link::AccessPoint;
}
std::atomic<bool> private_ap{false};
constexpr std::int64_t kFallbackUs = 600LL * 1000000;

// Set by the network task only while the HTTP server is stopped.
std::int64_t fallback_start = -1;

void wipe(void* data, std::size_t size) {
  auto bytes = static_cast<volatile unsigned char*>(data);
  while (size--) *bytes++ = 0;
}

bool load(wifi_config_t& config, bool fallback, bool& ap) {
  nvs_handle_t handle{};
  if (nvs_open("sb_home", NVS_READONLY, &handle) != ESP_OK) return false;
  Profile p{};
  std::size_t size = p.size();
  const auto err = nvs_get_blob(handle, "wifi_v1", p.data(), &size);
  bool usable = err == ESP_OK && size == p.size() && valid(p);
  if (usable && fallback) {
    Profile alt{};
    size = alt.size();
    usable = p[1] == 1 &&
             nvs_get_blob(handle, "fallback_v1", alt.data(), &size) == ESP_OK &&
             size == alt.size() && valid(alt) && alt[1] == 2 &&
             std::memcmp(&p[36], &alt[36], 64) != 0 &&
             std::memcmp(&p[4], &alt[4], 32) != 0;
    if (usable) p = alt;
    wipe(alt.data(), alt.size());
  }
  nvs_close(handle);
  if (usable) {
    ap = p[1] == 2;
    if (ap) {
      std::memcpy(config.ap.ssid, &p[4], p[2]);
      config.ap.ssid_len = p[2];
      std::memcpy(config.ap.password, &p[36], p[3]);
      config.ap.authmode = WIFI_AUTH_WPA2_PSK;
      config.ap.max_connection = 1;
    } else {
      std::memcpy(config.sta.ssid, &p[4], p[2]);
      std::memcpy(config.sta.password, &p[36], p[3]);
      config.sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;
      config.sta.sae_pwe_h2e = WPA3_SAE_PWE_BOTH;
    }
  }
  wipe(p.data(), p.size());
  return usable;
}

esp_err_t serve(httpd_req_t* req) {
  if (!serving.load() || !permitted.load() || !online()) return ESP_FAIL;
  const auto now = esp_timer_get_time();
  unsigned remaining = 0;
  if (fallback_start >= 0) {
    if (now < fallback_start || now - fallback_start >= kFallbackUs) return ESP_FAIL;
    remaining = static_cast<unsigned>((kFallbackUs - (now - fallback_start) + 999999) / 1000000);
  }
  const auto target = route(req->method == HTTP_GET ? "GET" : "", req->uri, req->content_len);
  diagnostics::Asset file{};
  char buffer[512]{};
  switch (target) {
    case Route::Page: file = diagnostics::lookup("/diagnostics"); break;
    case Route::Script: file = diagnostics::lookup("/diagnostics.js"); break;
    case Route::Style: file = diagnostics::lookup("/diagnostics.css"); break;
    case Route::Identify:
      file = {"text/plain", "SmartBenchPSU,Development,UNKNOWN,1\n"};
      break;
    case Route::ScpiStatus:
      file = {"text/plain", "UNAVAILABLE\n"};
      break;
    case Route::Preflight: {
      const char* mqtt = "disabled";
#ifdef CONFIG_SB_DIRECT_MQTT
      mqtt = direct::phase();
#endif
      const int n = std::snprintf(buffer,sizeof(buffer),
          R"({"schema":1,"source":"development","control_locked":true,)"
          R"("mqtt":"%s","network":"%s","ota_install":false,"physical_output":null,)"
          R"("independent_cutoff":null,"reverse_current_protection":null,"dps_readback":null})",
          mqtt,private_ap.load() ? "private_ap" : "station");
      if (n<=0 || static_cast<std::size_t>(n)>=sizeof(buffer)) return ESP_FAIL;
      file = {"application/json",buffer};
      break;
    }
    case Route::Status: {
      const Metrics metrics{static_cast<std::uint64_t>(now / 1000000),
                            esp_get_free_heap_size(), esp_get_minimum_free_heap_size(), remaining, station_restarts.load(), boot_info};
      file = {"application/json", status(private_ap, metrics, buffer, sizeof(buffer))};
      break;
    }
    default: return httpd_resp_send_404(req);
  }
  if (file.bytes.empty() || httpd_resp_set_type(req, file.mime.data()) != ESP_OK ||
      httpd_resp_set_hdr(req, "Cache-Control", "no-store") != ESP_OK ||
      httpd_resp_set_hdr(req, "X-Content-Type-Options", "nosniff") != ESP_OK ||
      httpd_resp_set_hdr(req, "Content-Security-Policy",
          "default-src 'self'; frame-ancestors 'none'; object-src 'none'; base-uri 'none'; form-action 'none'") != ESP_OK)
    return ESP_FAIL;
  return httpd_resp_send(req, file.bytes.data(), file.bytes.size());
}

httpd_handle_t listener(bool& cleanup_failed) {
  httpd_handle_t server = nullptr;
  httpd_config_t options = HTTPD_DEFAULT_CONFIG();
  options.lru_purge_enable = true;
  options.max_open_sockets = 3;
#ifdef ESP_PLATFORM
  options.stack_size = 8192;
  options.max_uri_handlers = 12;
#endif
  options.recv_wait_timeout = 3;
  options.send_wait_timeout = 3;
  if (httpd_start(&server, &options) != ESP_OK) return nullptr;
  for (auto path : {"/", "/diagnostics", "/diagnostics.css", "/diagnostics.js",
                    "/api/v1/diagnostics", "/api/v1/preflight", "/api/v1/scpi"}) {
    httpd_uri_t endpoint{};
    endpoint.uri = path;
    endpoint.method = HTTP_GET;
    endpoint.handler = serve;
    if (httpd_register_uri_handler(server, &endpoint) != ESP_OK) {
      cleanup_failed = httpd_stop(server) != ESP_OK;
      return nullptr;
    }
  }
#ifdef CONFIG_SB_DIRECT_MQTT
  for (auto method : {HTTP_GET, HTTP_POST}) {
    httpd_uri_t endpoint{};
    endpoint.uri = "/api/v1/mqtt-settings";
    endpoint.method = method;
    endpoint.handler = [](httpd_req_t* req) -> esp_err_t {
      if (!serving.load() || !permitted.load() || !online()) return ESP_FAIL;
      if (fallback_start >= 0 && (esp_timer_get_time() < fallback_start ||
          esp_timer_get_time() - fallback_start >= kFallbackUs)) return ESP_FAIL;
      return req->method == HTTP_GET ? direct::settings_get(req) : direct::settings_post(req);
    };
    if (httpd_register_uri_handler(server, &endpoint) != ESP_OK) {
      cleanup_failed = httpd_stop(server) != ESP_OK;
      return nullptr;
    }
  }
#endif
  return server;
}

void event(void*, esp_event_base_t base, int32_t id, void*) {
  // A delayed station event must never mark a stopped radio or AP ready.
  if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
    auto expected = Link::Connecting;
    link.compare_exchange_strong(expected, Link::Station);
  }
  if ((base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) ||
      (base == IP_EVENT && id == IP_EVENT_STA_LOST_IP)) {
    auto expected = Link::Station;
    link.compare_exchange_strong(expected, Link::Connecting);
  }
}

esp_err_t initialize(wifi_config_t& config) {
  if (esp_netif_init() != ESP_OK || esp_event_loop_create_default() != ESP_OK)
    return ESP_FAIL;
  auto* iface = private_ap ? esp_netif_create_default_wifi_ap()
                           : esp_netif_create_default_wifi_sta();
  if (!iface) return ESP_FAIL;
  if (!private_ap && esp_netif_set_hostname(iface, "smartbenchpsu") != ESP_OK)
    ESP_LOGW(tag, "DHCP hostname unavailable");
  wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
  init.nvs_enable = 0;
  if (esp_wifi_init(&init) != ESP_OK) return ESP_FAIL;
  if (esp_wifi_set_storage(WIFI_STORAGE_RAM) != ESP_OK ||
      esp_wifi_set_mode(private_ap ? WIFI_MODE_AP : WIFI_MODE_STA) != ESP_OK ||
      esp_wifi_set_config(private_ap ? WIFI_IF_AP : WIFI_IF_STA, &config) != ESP_OK ||
      (!private_ap &&
       (esp_event_handler_register(WIFI_EVENT, WIFI_EVENT_STA_DISCONNECTED, event, nullptr) != ESP_OK ||
        esp_event_handler_register(IP_EVENT, ESP_EVENT_ANY_ID, event, nullptr) != ESP_OK)) ||
      esp_wifi_start() != ESP_OK) {
    esp_wifi_deinit();
    return ESP_FAIL;
  }
  return ESP_OK;
}

void run() {
  wifi_config_t config{};
  bool direct = false;
  if (!load(config, false, direct)) {
    report("profile_unavailable");
    return;
  }
  link.store(Link::Down);
  private_ap.store(direct);
  const bool started = permitted.load() && initialize(config) == ESP_OK;
  wipe(&config, sizeof(config));
  if (!started) {
    report("init_failed");
    return;
  }
  report(direct ? "direct_ap" : "station_start");
  if (direct) link.store(Link::AccessPoint);
  bool ap_created = direct;
  bool fallback_allowed = !direct;
  fallback_start = -1;
  httpd_handle_t server = nullptr;
  unsigned wait_ticks = 0;
  unsigned failures = 0;
  // Do not load station credentials until the temporary service is down.
  // Failure to stop either service is terminal. Never start a second one.
  auto stop_mode = [&]() {
    serving.store(false);
    link.store(Link::Down);
    if (server) {
      if (httpd_stop(server) != ESP_OK) return false;
      server = nullptr;
    }
    if (esp_wifi_stop() != ESP_OK) return false;
    fallback_start = -1;
    return true;
  };
  enum class Start { Running, Retry, Abort };
  auto activate = [&](bool to_ap) {
    if (!permitted.load()) return Start::Abort;
    if (to_ap && !ap_created) {
      if (!esp_netif_create_default_wifi_ap()) return Start::Retry;
      ap_created = true;
    }
    private_ap.store(to_ap);
    if (esp_wifi_set_mode(to_ap ? WIFI_MODE_AP : WIFI_MODE_STA) != ESP_OK ||
        esp_wifi_set_config(to_ap ? WIFI_IF_AP : WIFI_IF_STA, &config) != ESP_OK)
      return Start::Retry;
    if (!permitted.load()) return Start::Abort;
    if (esp_wifi_start() != ESP_OK) {
      // A failed start can leave a partially initialized driver.
      return esp_wifi_stop() == ESP_OK ? Start::Retry : Start::Abort;
    }
    if (to_ap) {
      fallback_start = esp_timer_get_time();
      link.store(Link::AccessPoint);
    }
    failures = wait_ticks = 0;
    return Start::Running;
  };
  bool restoring = false;
  unsigned retry_delay = 0;
  unsigned listener_delay = 0;
  while (permitted.load()) {
#ifdef CONFIG_SB_DIRECT_MQTT
    const auto elapsed = static_cast<std::uint64_t>(esp_timer_get_time()/1000000);
    direct::tick(!private_ap.load() && link.load()==Link::Station,
                 {elapsed,esp_get_free_heap_size(),esp_get_minimum_free_heap_size(),
                  0,station_restarts.load(),boot_info});
#endif
    if (restoring) {
      if (retry_delay) {
        --retry_delay;
        vTaskDelay(pdMS_TO_TICKS(1000));
        continue;
      }
      bool ap = false;
      const auto result = load(config, false, ap) && !ap ? activate(false) : Start::Retry;
      wipe(&config, sizeof(config));
      if (result == Start::Abort) break;
      if (result == Start::Retry) {
        report("station_retry");
        retry_delay = network::NetworkOwner::kAttemptMs / 1000;
        continue;
      }
      restoring = false;
      ++station_restarts;
      report("station_restart");
    }
    if (!direct && private_ap.load()) {
      const auto now = esp_timer_get_time();
      if (now < fallback_start || now - fallback_start >= kFallbackUs) {
        report("fallback_end");
        if (!stop_mode()) break;
        restoring = true;
        continue;
      }
    }
    if (online()) {
      if (!server) {
        if (listener_delay) {
          --listener_delay;
          vTaskDelay(pdMS_TO_TICKS(1000));
          continue;
        }
        bool cleanup_failed = false;
        server = listener(cleanup_failed);
        if (cleanup_failed) break;
        if (!server) {
          report("http_retry");
          listener_delay = network::NetworkOwner::kAttemptMs / 1000;
          continue;
        }
        serving.store(true);
        report(private_ap.load() ? "ap_http" : "station_http");
      }
      if (!private_ap.load()) fallback_allowed = true;
      wait_ticks = failures = 0;
    } else {
      listener_delay = 0;
      serving.store(false);
      if (server) {
        report("station_lost");
        if (httpd_stop(server) != ESP_OK) break;
        server = nullptr;
      }
      if (wait_ticks == 0) {
        if (failures == network::NetworkOwner::kAttempts) {
          bool ap = false;
          if (fallback_allowed && load(config, true, ap)) {
            // Consume the single outage window even when AP startup fails.
            fallback_allowed = false;
            const auto result = ap && stop_mode() ? activate(true) : Start::Abort;
            wipe(&config, sizeof(config));
            if (result == Start::Abort) break;
            restoring = result == Start::Retry;
            report(restoring ? "fallback_failed" : "fallback_start");
            continue;
          }
          report("station_backoff");
          failures = 0;
          wait_ticks = 60;
        } else {
          ++failures;
          auto down = Link::Down;
          link.compare_exchange_strong(down, Link::Connecting);
          if (link.load() == Link::Connecting) esp_wifi_connect();
          wait_ticks = network::NetworkOwner::kAttemptMs / 1000;
        }
      }
      --wait_ticks;
    }
    vTaskDelay(pdMS_TO_TICKS(1000));
  }
#ifdef CONFIG_SB_DIRECT_MQTT
  direct::tick(false, {});
#endif
  const bool revoked = !permitted.load();
  serving.store(false);
  permitted.store(false);
  link.store(Link::Down);
  if (server) httpd_stop(server);
  esp_wifi_stop();
  esp_wifi_deinit();
  report(revoked ? "revoked" : "service_failed");
}
}  // namespace

void supervise(runtime::Snapshot snapshot) {
  if (!safe_snapshot(snapshot)) permitted.store(false);
}

void start(runtime::Snapshot snapshot, BootInfo boot) {
  if (!safe_snapshot(snapshot)) return;
  boot_info = boot;
  permitted.store(true);
  if (xTaskCreate([](void*) { run(); vTaskDelete(nullptr); }, "home_view", 6144,
                  nullptr, 2, nullptr) != pdPASS) {
    permitted.store(false);
    report("task_failed");
  }
}
}  // namespace smartbenchpsu::home
