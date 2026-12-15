#pragma once

#include "diagnostics.hpp"

#include <array>
#include <cstdio>
#include <string_view>

namespace smartbenchpsu::home {

// Versioned NVS blob. The Wi-Fi driver receives only a validated RAM copy.
using Profile = std::array<unsigned char, 100>;

inline bool valid(const Profile& p) {
  // version, mode (1 station, 2 private AP), SSID length, key length
  if (p[0] != 1 || (p[1] != 1 && p[1] != 2) || !p[2] || p[2] > 32 ||
      p[3] < (p[1] == 2 ? 16 : 8) || p[3] > 63) return false;
  for (unsigned i = 0; i < 32; ++i) {
    const auto ch = p[4 + i];
    if (i < p[2] ? ch < 32 || ch == 127 : ch != 0) return false;
  }
  for (unsigned i = 0; i < 64; ++i) {
    const auto ch = p[36 + i];
    if (i < p[3] ? ch < 32 || ch > 126 : ch != 0) return false;
  }
  return true;
}

enum class Route { Reject, Page, Script, Style, Status };

inline Route route(std::string_view method, std::string_view uri,
                   std::size_t body_size) {
  if (method != "GET" || body_size != 0) return Route::Reject;
  if (uri == "/" || uri == "/diagnostics") return Route::Page;
  if (uri == "/diagnostics.css") return Route::Style;
  if (uri == "/diagnostics.js") return Route::Script;
  if (uri == "/api/v1/diagnostics") return Route::Status;
  return Route::Reject;
}

inline bool safe_snapshot(runtime::Snapshot s) {
  return s.booted && s.state == SafetyState::FaultLatched &&
         !s.output_requested && !s.output_control_capable;
}

struct Metrics {
  std::uint64_t uptime_s;
  std::uint32_t free_heap;
  std::uint32_t min_heap;
  unsigned fallback_seconds = 0;
  unsigned station_restarts = 0;
};

inline std::string_view status(bool private_ap, Metrics m, char* buffer, std::size_t capacity) {
  if (!buffer || !capacity) return {};
  char remaining[5] = "null";
  if (m.fallback_seconds) {
    if (!private_ap || m.fallback_seconds > 600) return {};
    std::snprintf(remaining, sizeof(remaining), "%u", m.fallback_seconds);
  }
  const int length = std::snprintf(buffer, capacity,
      R"({"schema":1,"source":"development","simulation_only":false,"network":"%s",)"
      R"("control_locked":true,"physical_output":null,"telemetry":null,)"
      R"("uptime_s":%llu,"free_heap_bytes":%lu,"min_heap_bytes":%lu,"fallback_remaining_s":%s,"station_restarts":%u})",
      private_ap ? "private_ap" : "station",
      static_cast<unsigned long long>(m.uptime_s),
      static_cast<unsigned long>(m.free_heap), static_cast<unsigned long>(m.min_heap), remaining, m.station_restarts);
  if (length <= 0 || static_cast<std::size_t>(length) >= capacity) {
    buffer[0] = 0;
    return {};
  }
  return {buffer, static_cast<std::size_t>(length)};
}

void start(runtime::Snapshot snapshot);
void supervise(runtime::Snapshot snapshot);

}  // namespace smartbenchpsu::home
