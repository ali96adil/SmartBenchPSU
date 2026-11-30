#include "smartbenchpsu/mqtt_policy.hpp"

#include <cstdio>

namespace smartbenchpsu::mqtt {
namespace {

const char* entity_name(Entity entity) {
  switch (entity) {
    case Entity::Voltage: return "voltage";
    case Entity::Current: return "current";
    case Entity::Power: return "power";
    case Entity::OutputState: return "output";
    case Entity::Availability: return "availability";
  }
  return nullptr;
}

const char* ha_domain(Entity entity) {
  switch (entity) {
    case Entity::Voltage:
    case Entity::Current:
    case Entity::Power:
      return "sensor";
    case Entity::OutputState:
      return "binary_sensor";
    case Entity::Availability:
      return nullptr;
  }
  return nullptr;
}

bool format_topic(const char* format, const char* device_id,
                  const char* entity, char* output,
                  std::size_t output_capacity) {
  if (output == nullptr || output_capacity == 0U) return false;
  char candidate[kMaxTopicBytes]{};
  const int length = std::snprintf(candidate, sizeof(candidate), format,
                                   device_id, entity);
  if (length < 0 || static_cast<std::size_t>(length) >= sizeof(candidate) ||
      static_cast<std::size_t>(length) + 1U > output_capacity) {
    return false;
  }
  for (int i = 0; i <= length; ++i) output[i] = candidate[i];
  return true;
}

}  // namespace

bool valid_device_id(std::string_view device_id) {
  if (device_id.empty() || device_id.size() > kMaxDeviceIdBytes) return false;
  for (const char ch : device_id) {
    const bool allowed = (ch >= 'a' && ch <= 'z') ||
                         (ch >= '0' && ch <= '9') || ch == '-' || ch == '_';
    if (!allowed) return false;
  }
  return true;
}

bool build_state_topic(Entity entity, std::string_view device_id, char* output,
                       std::size_t output_capacity) {
  const char* name = entity_name(entity);
  if (name == nullptr || !valid_device_id(device_id)) return false;
  char id[kMaxDeviceIdBytes + 1U]{};
  for (std::size_t i = 0U; i < device_id.size(); ++i) id[i] = device_id[i];
  if (entity == Entity::Availability) {
    return format_topic("smartbenchpsu/%s/availability", id, name, output,
                        output_capacity);
  }
  return format_topic("smartbenchpsu/%s/telemetry/%s", id, name, output,
                      output_capacity);
}

bool build_discovery_topic(Entity entity, std::string_view device_id,
                           char* output, std::size_t output_capacity) {
  const char* name = entity_name(entity);
  const char* domain = ha_domain(entity);
  if (name == nullptr || domain == nullptr || !valid_device_id(device_id)) {
    return false;
  }
  char id[kMaxDeviceIdBytes + 1U]{};
  for (std::size_t i = 0U; i < device_id.size(); ++i) id[i] = device_id[i];
  char format[96]{};
  const int length = std::snprintf(format, sizeof(format),
                                   "homeassistant/%s/smartbenchpsu_%%s_%s/config",
                                   domain, name);
  if (length < 0 || static_cast<std::size_t>(length) >= sizeof(format)) {
    return false;
  }
  return format_topic(format, id, name, output, output_capacity);
}

bool allows_publish(std::string_view topic, std::string_view device_id) {
  if (!valid_device_id(device_id)) return false;
  char expected[kMaxTopicBytes]{};
  constexpr Entity state_entities[] = {Entity::Voltage, Entity::Current,
                                       Entity::Power, Entity::OutputState,
                                       Entity::Availability};
  for (const Entity entity : state_entities) {
    if (build_state_topic(entity, device_id, expected, sizeof(expected)) &&
        topic == expected) {
      return true;
    }
  }
  constexpr Entity discovery_entities[] = {Entity::Voltage, Entity::Current,
                                           Entity::Power, Entity::OutputState};
  for (const Entity entity : discovery_entities) {
    if (build_discovery_topic(entity, device_id, expected, sizeof(expected)) &&
        topic == expected) {
      return true;
    }
  }
  return false;
}

bool allows_subscribe(std::string_view topic, std::string_view device_id) {
  (void)topic;
  (void)device_id;
  return false;
}

}  // namespace smartbenchpsu::mqtt
