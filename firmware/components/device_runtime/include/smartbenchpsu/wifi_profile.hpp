#pragma once

#include <array>

namespace smartbenchpsu::wifi {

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

}  // namespace smartbenchpsu::wifi
