#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace smartbenchpsu::mqtt {

constexpr std::size_t kMaxDeviceIdBytes = 32U;
constexpr std::size_t kMaxTopicBytes = 160U;

enum class Entity { Voltage, Current, Power, OutputState, Availability };

bool valid_device_id(std::string_view device_id);
bool build_state_topic(Entity entity, std::string_view device_id,
                       char* output, std::size_t output_capacity);
bool build_discovery_topic(Entity entity, std::string_view device_id,
                           char* output, std::size_t output_capacity);
bool allows_publish(std::string_view topic, std::string_view device_id);
// This version exposes telemetry only; no MQTT control subscription is allowed.
bool allows_subscribe(std::string_view topic, std::string_view device_id);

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

struct Publication {
  char topic[kMaxTopicBytes]{};
  char payload[20]{};
  bool retain{false};
};

bool prepare_publication(Entity entity, std::string_view device_id,
                         const Reading& reading, std::uint64_t now_ms,
                         std::uint64_t max_age_ms, Publication& result);
bool prepare_last_will(std::string_view device_id, Publication& result);

}  // namespace smartbenchpsu::mqtt
