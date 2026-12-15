#pragma once

#include "smartbenchpsu/readback.hpp"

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

using readback::OutputReadback;
using readback::Reading;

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

// Single owner, one QoS 1 publication in flight. The transport maps each
// local ticket to a packet ID within one connection and confirms PUBACK.
enum class Action { Wait, Publish, AbortConnection };

struct Packet {
  Discovery message{};  // Space for either discovery or scalar payload.
  std::uint64_t ticket{};
};

class Delivery final {
 public:
  static constexpr std::uint64_t kAckTimeoutMs = 5000;
  // Call only after a verified connection with prepare_last_will installed.
  bool connected(std::string_view device_id, std::uint64_t now_ms,
                 std::uint64_t max_age_ms);
  void disconnect();
  Action next(const Reading& latest, std::uint64_t now_ms, Packet& packet);
  bool acknowledge(std::uint64_t ticket, std::uint64_t now_ms);

 private:
  enum class Phase { Closed, InitialOffline, Discover, Idle, States, Online, Offline };
  Phase phase_{Phase::Closed};
  PublishSchedule schedule_{};
  char id_[kMaxDeviceIdBytes + 1]{};
  Reading batch_{};
  std::size_t index_{};
  bool announce_{};
  bool pending_{};
  std::uint64_t ticket_{};
  std::uint64_t sent_ms_{};
  std::uint64_t last_ms_{};
  std::uint64_t max_age_ms_{};
};

}  // namespace smartbenchpsu::mqtt
