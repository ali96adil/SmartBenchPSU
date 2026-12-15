#pragma once

#include "diagnostics.hpp"
#include "smartbenchpsu/ota_trial.hpp"

#include "smartbenchpsu/wifi_profile.hpp"
#include <cstdio>
#include <string_view>

namespace smartbenchpsu::home {

using wifi::Profile;
using wifi::valid;

enum class Route { Reject, Page, Script, Style, Status, Preflight, Identify, ScpiStatus };

inline Route route(std::string_view method, std::string_view uri,
                   std::size_t body_size) {
  if (method != "GET" || body_size != 0) return Route::Reject;
  if (uri == "/" || uri == "/diagnostics") return Route::Page;
  if (uri == "/diagnostics.css") return Route::Style;
  if (uri == "/diagnostics.js") return Route::Script;
  if (uri == "/api/v1/diagnostics") return Route::Status;
  if (uri == "/api/v1/preflight") return Route::Preflight;
  if (uri == "/api/v1/scpi?cmd=*IDN%3F") return Route::Identify;
  if (uri == "/api/v1/scpi?cmd=SYST%3ASTAT%3F") return Route::ScpiStatus;
  return Route::Reject;
}

inline bool safe_snapshot(runtime::Snapshot s) {
  return s.booted && s.state == SafetyState::FaultLatched &&
         !s.output_requested && !s.output_control_capable;
}

enum class Settings { Unknown, Default, Loaded, Rejected, StorageError };
struct BootInfo {
  update::Image image = update::Image::Unknown;
  Settings settings = Settings::Unknown;
};

struct Metrics {
  std::uint64_t uptime_s;
  std::uint32_t free_heap;
  std::uint32_t min_heap;
  unsigned fallback_seconds = 0;
  unsigned station_restarts = 0;
  BootInfo boot{};
};

inline std::string_view status(bool private_ap, Metrics m, char* buffer, std::size_t capacity) {
  if (!buffer || !capacity) return {};
  char remaining[5] = "null";
  if (m.fallback_seconds) {
    if (!private_ap || m.fallback_seconds > 600) return {};
    std::snprintf(remaining, sizeof(remaining), "%u", m.fallback_seconds);
  }
  const char* image = "unknown";
  switch (m.boot.image) {
    case update::Image::Factory: image = "factory"; break;
    case update::Image::Valid: image = "valid"; break;
    case update::Image::Pending: image = "pending"; break;
    default: break;
  }
  const char* settings = "unknown";
  switch (m.boot.settings) {
    case Settings::Default: settings = "default"; break;
    case Settings::Loaded: settings = "loaded"; break;
    case Settings::Rejected: settings = "rejected"; break;
    case Settings::StorageError: settings = "storage_error"; break;
    default: break;
  }
  const int length = std::snprintf(buffer, capacity,
      R"({"schema":1,"source":"development","simulation_only":false,"network":"%s",)"
      R"("control_locked":true,"physical_output":null,"telemetry":null,)"
      R"("uptime_s":%llu,"free_heap_bytes":%lu,"min_heap_bytes":%lu,"fallback_remaining_s":%s,"station_restarts":%u,)"
      R"("boot_image":"%s","settings":"%s"})",
      private_ap ? "private_ap" : "station",
      static_cast<unsigned long long>(m.uptime_s),
      static_cast<unsigned long>(m.free_heap), static_cast<unsigned long>(m.min_heap), remaining, m.station_restarts, image, settings);
  if (length <= 0 || static_cast<std::size_t>(length) >= capacity) {
    buffer[0] = 0;
    return {};
  }
  return {buffer, static_cast<std::size_t>(length)};
}

void start(runtime::Snapshot snapshot, BootInfo boot = {});
void supervise(runtime::Snapshot snapshot);

}  // namespace smartbenchpsu::home
