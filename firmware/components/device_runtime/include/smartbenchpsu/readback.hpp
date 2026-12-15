#pragma once

#include <cstdint>

namespace smartbenchpsu::readback {

// Only independently validated readback belongs here. A requested output
// state or a provisional register interpretation is not readback.
enum class OutputReadback { Unknown, Off, On };
struct Reading {
  std::uint32_t millivolts{};
  std::uint32_t milliamps{};
  std::uint32_t milliwatts{};
  OutputReadback output{OutputReadback::Unknown};
  std::uint64_t captured_ms{};
  bool valid{false};
};

inline bool fresh(const Reading& reading, std::uint64_t now_ms, std::uint64_t max_age_ms) {
  return reading.valid && max_age_ms != 0 &&
      reading.captured_ms <= now_ms && now_ms - reading.captured_ms <= max_age_ms &&
      (reading.output == OutputReadback::On || reading.output == OutputReadback::Off);
}

}  // namespace smartbenchpsu::readback
