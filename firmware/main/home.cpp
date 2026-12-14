#include "home.hpp"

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
constexpr char tag[] = "home";
std::atomic<bool> permitted{false};
std::atomic<bool> ready{false};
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
  if (!permitted.load() || !ready.load()) return ESP_FAIL;
  const auto now = esp_timer_get_time();
  unsigned remaining = 0;
  if (fallback_start >= 0) {
    if (now < fallback_start || now - fallback_start >= kFallbackUs) return ESP_FAIL;
    remaining = static_cast<unsigned>((kFallbackUs - (now - fallback_start) + 999999) / 1000000);
  }
  const auto target = route(req->method == HTTP_GET ? "GET" : "", req->uri, req->content_len);
  diagnostics::Asset file{};
  char buffer[320]{};
  switch (target) {
    case Route::Page: file = diagnostics::lookup("/diagnostics"); break;
    case Route::Script: file = diagnostics::lookup("/diagnostics.js"); break;
    case Route::Style: file = diagnostics::lookup("/diagnostics.css"); break;
    case Route::Status: {
      const Metrics metrics{static_cast<std::uint64_t>(now / 1000000),
                            esp_get_free_heap_size(), esp_get_minimum_free_heap_size(), remaining};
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

httpd_handle_t listener() {
  httpd_handle_t server = nullptr;
  httpd_config_t options = HTTPD_DEFAULT_CONFIG();
  options.lru_purge_enable = true;
  options.max_open_sockets = 3;
  options.recv_wait_timeout = 3;
  options.send_wait_timeout = 3;
  if (httpd_start(&server, &options) != ESP_OK) return nullptr;
  for (auto path : {"/", "/diagnostics", "/diagnostics.css", "/diagnostics.js",
                    "/api/v1/diagnostics"}) {
    httpd_uri_t endpoint{};
    endpoint.uri = path;
    endpoint.method = HTTP_GET;
    endpoint.handler = serve;
    if (httpd_register_uri_handler(server, &endpoint) != ESP_OK) {
      httpd_stop(server);
      return nullptr;
    }
  }
  return server;
}

void event(void*, esp_event_base_t base, int32_t id, void*) {
  if (private_ap.load()) return;
  if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) ready.store(true);
  if ((base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) ||
      (base == IP_EVENT && id == IP_EVENT_STA_LOST_IP)) ready.store(false);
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
    ESP_LOGI(tag, "Home profile missing or invalid; offline");
    return;
  }
  private_ap.store(direct);
  const bool started = permitted.load() && initialize(config) == ESP_OK;
  wipe(&config, sizeof(config));
  if (!started) {
    ESP_LOGW(tag, "Home network unavailable");
    return;
  }
  if (direct) ready.store(true);
  bool ap_created = direct;
  bool fallback_allowed = !direct;
  fallback_start = -1;
  httpd_handle_t server = nullptr;
  unsigned wait_ticks = 0;
  unsigned failures = 0;
  // Only one radio mode and one listener at a time. Never bridge networks.
  auto switch_mode = [&](bool to_ap) {
    if (server) {
      if (httpd_stop(server) != ESP_OK) return false;
      server = nullptr;
    }
    ready.store(false);
    if (esp_wifi_stop() != ESP_OK) return false;
    if (to_ap && !ap_created) {
      if (!esp_netif_create_default_wifi_ap()) return false;
      ap_created = true;
    }
    fallback_start = -1;
    private_ap.store(to_ap);
    ready.store(false);
    if (!permitted.load() ||
        esp_wifi_set_mode(to_ap ? WIFI_MODE_AP : WIFI_MODE_STA) != ESP_OK ||
        esp_wifi_set_config(to_ap ? WIFI_IF_AP : WIFI_IF_STA, &config) != ESP_OK ||
        esp_wifi_start() != ESP_OK) return false;
    if (to_ap) {
      fallback_allowed = false;
      fallback_start = esp_timer_get_time();
      ready.store(true);
    }
    failures = wait_ticks = 0;
    return true;
  };
  while (permitted.load()) {
    if (!direct && private_ap.load()) {
      const auto now = esp_timer_get_time();
      if (now < fallback_start || now - fallback_start >= kFallbackUs) {
        bool ap = false;
        const bool restored = load(config, false, ap) && !ap && switch_mode(false);
        wipe(&config, sizeof(config));
        if (!restored) break;
        continue;
      }
    }
    if (ready.load()) {
      if (!server) {
        server = listener();
        if (!server) break;
        ESP_LOGI(tag, "Read-only diagnostics available");
      }
      if (!private_ap.load()) fallback_allowed = true;
      wait_ticks = failures = 0;
    } else {
      if (server) {
        if (httpd_stop(server) != ESP_OK) break;
        server = nullptr;
      }
      if (wait_ticks == 0) {
        if (failures == network::NetworkOwner::kAttempts) {
          bool ap = false;
          if (fallback_allowed && load(config, true, ap)) {
            const bool switched = ap && switch_mode(true);
            wipe(&config, sizeof(config));
            if (!switched) break;
            continue;
          }
          // No explicit private fallback. Stay in station mode.
          failures = 0;
          wait_ticks = 60;
        } else {
          ++failures;
          esp_wifi_connect();
          wait_ticks = network::NetworkOwner::kAttemptMs / 1000;
        }
      }
      --wait_ticks;
    }
    vTaskDelay(pdMS_TO_TICKS(1000));
  }
  permitted.store(false);
  ready.store(false);
  if (server) httpd_stop(server);
  esp_wifi_stop();
  esp_wifi_deinit();
}
}  // namespace

void supervise(runtime::Snapshot snapshot) {
  if (!safe_snapshot(snapshot)) permitted.store(false);
}

void start(runtime::Snapshot snapshot) {
  if (!safe_snapshot(snapshot)) return;
  permitted.store(true);
  if (xTaskCreate([](void*) { run(); vTaskDelete(nullptr); }, "home_view", 6144,
                  nullptr, 2, nullptr) != pdPASS) {
    permitted.store(false);
    ESP_LOGW(tag, "No diagnostics task");
  }
}
}  // namespace smartbenchpsu::home
