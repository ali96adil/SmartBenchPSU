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

enum class PublishPlan { None, Offline, StateThenOnline, State };

// One serialized owner per verified broker connection. This plans local
// work only. On any delivery failure the transport must call disconnect().
class PublishSchedule final {
 public:
  static constexpr std::uint64_t kIntervalMs = 1000;
  void connected(std::uint64_t now_ms);
  void disconnect() { connected_ = false; }
  PublishPlan poll(const Reading& reading, std::uint64_t now_ms,
                   std::uint64_t max_age_ms);

 private:
  bool connected_{false};
  bool initial_{true};
  bool online_{false};
  bool sent_{false};
  std::uint64_t after_ms_{0};
  std::uint64_t last_ms_{0};
  std::uint64_t last_sent_ms_{0};
  std::uint64_t last_capture_ms_{0};
};

struct Discovery {
  char topic[kMaxTopicBytes]{};
  char payload[640]{};
  bool retain{false};
};

bool prepare_discovery(Entity entity, std::string_view device_id, Discovery& result);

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
