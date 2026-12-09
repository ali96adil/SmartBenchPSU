#pragma once

#include <cstddef>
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

}  // namespace smartbenchpsu::mqtt
