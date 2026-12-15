#include "smartbenchpsu/mqtt_policy.hpp"

#include <cstdio>
#include <cstring>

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
  if (device_id.empty() || device_id == "simulator" || device_id.size() > kMaxDeviceIdBytes) return false;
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

void PublishSchedule::connected(std::uint64_t now_ms) {
  connected_ = true;
  initial_ = true;
  online_ = false;
  sent_ = false;
  last_ms_ = after_ms_ = last_capture_ms_ = now_ms;
}

PublishPlan PublishSchedule::poll(const Reading& reading, std::uint64_t now_ms,
                                  std::uint64_t max_age_ms) {
  if (!connected_) return PublishPlan::None;
  if (now_ms < last_ms_) {
    disconnect();
    return PublishPlan::Offline;
  }
  last_ms_ = now_ms;
  if (initial_) {
    initial_ = false;
    return PublishPlan::Offline;
  }
  if (!fresh(reading, now_ms, max_age_ms) ||
      reading.captured_ms <= after_ms_ || reading.captured_ms < last_capture_ms_) {
    if (!online_) return PublishPlan::None;
    online_ = false;
    after_ms_ = now_ms;
    return PublishPlan::Offline;
  }
  if (reading.captured_ms == last_capture_ms_ ||
      (sent_ && now_ms - last_sent_ms_ < kIntervalMs)) return PublishPlan::None;
  last_capture_ms_ = reading.captured_ms;
  last_sent_ms_ = now_ms;
  sent_ = true;
  const bool was_online = online_;
  online_ = true;
  return was_online ? PublishPlan::State : PublishPlan::StateThenOnline;
}

bool prepare_discovery(Entity entity, std::string_view device_id, Discovery& result) {
  result = {};
  // The restricted ASCII identifier alphabet also excludes JSON metacharacters.
  if (!valid_device_id(device_id)) return false;
  const char* attributes = nullptr;
  switch (entity) {
    case Entity::Voltage:
      attributes = R"("name":"Voltage","device_class":"voltage","unit_of_measurement":"V","state_class":"measurement")";
      break;
    case Entity::Current:
      attributes = R"("name":"Current","device_class":"current","unit_of_measurement":"A","state_class":"measurement")";
      break;
    case Entity::Power:
      attributes = R"("name":"Power","device_class":"power","unit_of_measurement":"W","state_class":"measurement")";
      break;
    case Entity::OutputState:
      attributes = R"("name":"Output readback","payload_on":"ON","payload_off":"OFF")";
      break;
    default: return false;
  }
  char state[kMaxTopicBytes]{};
  char availability[kMaxTopicBytes]{};
  if (!build_state_topic(entity, device_id, state, sizeof(state)) ||
      !build_state_topic(Entity::Availability, device_id, availability,
                         sizeof(availability))) return false;
  const auto length = static_cast<int>(device_id.size());
  const int size = std::snprintf(
      result.payload, sizeof(result.payload),
      R"({%s,"unique_id":"smartbenchpsu_%.*s_%s","state_topic":"%s",)"
      R"("availability_topic":"%s","payload_available":"online","payload_not_available":"offline",)"
      R"("device":{"identifiers":["smartbenchpsu_%.*s"],"name":"SmartBenchPSU %.*s"}})",
      attributes, length, device_id.data(), entity_name(entity), state, availability,
      length, device_id.data(), length, device_id.data());
  if (size <= 0 || static_cast<std::size_t>(size) >= sizeof(result.payload) ||
      !build_discovery_topic(entity, device_id, result.topic, sizeof(result.topic))) {
    result = {};
    return false;
  }
  result.retain = true;
  return true;
}

bool prepare_publication(Entity entity, std::string_view device_id,
                         const Reading& reading, std::uint64_t now_ms,
                         std::uint64_t max_age_ms, Publication& result) {
  result = {};
  Publication candidate{};
  if (!build_state_topic(entity, device_id, candidate.topic,
                         sizeof(candidate.topic))) return false;

  const bool available = fresh(reading, now_ms, max_age_ms);
  if (!available && entity != Entity::Availability) return false;

  const char* label = nullptr;
  std::uint32_t milli = 0;
  switch (entity) {
    case Entity::Availability:
      label = available ? "online" : "offline";
      candidate.retain = true;
      break;
    case Entity::OutputState:
      label = reading.output == OutputReadback::On ? "ON" : "OFF";
      break;
    case Entity::Voltage: milli = reading.millivolts; break;
    case Entity::Current: milli = reading.milliamps; break;
    case Entity::Power: milli = reading.milliwatts; break;
    default: return false;
  }
  const auto capacity = sizeof(candidate.payload);
  const int n = label
      ? std::snprintf(candidate.payload, capacity, "%s", label)
      : std::snprintf(candidate.payload, capacity, "%lu.%03lu",
                      static_cast<unsigned long>(milli / 1000U),
                      static_cast<unsigned long>(milli % 1000U));
  if (n <= 0 || static_cast<std::size_t>(n) >= capacity) return false;
  result = candidate;
  return true;
}

bool prepare_last_will(std::string_view device_id, Publication& result) {
  return prepare_publication(Entity::Availability, device_id, {}, 0, 0, result);
}

namespace {
constexpr Entity kEntities[] = {Entity::Voltage, Entity::Current, Entity::Power,
                                Entity::OutputState};
constexpr auto kEntityCount = sizeof(kEntities) / sizeof(kEntities[0]);
}  // namespace

void Delivery::disconnect() {
  phase_ = Phase::Closed;
  pending_ = false;
  schedule_.disconnect();
  batch_ = {};
  // Preserve ticket_ across reconnects to reject late acknowledgements.
}

bool Delivery::connected(std::string_view id, std::uint64_t now, std::uint64_t age) {
  if (phase_ != Phase::Closed || !valid_device_id(id) || age == 0) return false;
  std::memcpy(id_, id.data(), id.size());
  id_[id.size()] = 0;
  max_age_ms_ = age;
  last_ms_ = now;
  schedule_.connected(now);
  schedule_.poll({}, now, age);  // InitialOffline is sent explicitly below.
  phase_ = Phase::InitialOffline;
  return true;
}

Action Delivery::next(const Reading& latest, std::uint64_t now, Packet& packet) {
  packet = {};
  const auto abort = [&]() {
    packet = {};
    disconnect();
    return Action::AbortConnection;
  };
  if (phase_ == Phase::Closed || now < last_ms_) return abort();
  last_ms_ = now;
  if ((phase_ == Phase::States || phase_ == Phase::Online) &&
      (!fresh(batch_, now, max_age_ms_) || !fresh(latest, now, max_age_ms_) ||
       latest.output != batch_.output || latest.captured_ms < batch_.captured_ms)) return abort();
  if (pending_) {
    if (now - sent_ms_ >= kAckTimeoutMs) return abort();
    return Action::Wait;
  }
  if (phase_ == Phase::Idle) {
    const auto plan = schedule_.poll(latest, now, max_age_ms_);
    if (plan == PublishPlan::None) return Action::Wait;
    if (plan == PublishPlan::Offline) {
      phase_ = Phase::Offline;
    } else {
      index_ = 0;
      batch_ = latest;
      announce_ = plan == PublishPlan::StateThenOnline;
      phase_ = Phase::States;
    }
  }
  auto& msg = packet.message;
  if (phase_ == Phase::Discover) {
    if (!prepare_discovery(kEntities[index_], id_, msg)) return abort();
  } else {
    Publication item{};
    const auto entity = phase_ == Phase::States ? kEntities[index_] : Entity::Availability;
    const bool offline = phase_ == Phase::Offline || phase_ == Phase::InitialOffline;
    if (!prepare_publication(entity, id_, offline ? Reading{} : batch_, now, max_age_ms_, item))
      return abort();
    std::memcpy(msg.topic, item.topic, sizeof(item.topic));
    std::memcpy(msg.payload, item.payload, sizeof(item.payload));
    msg.retain = item.retain;
  }
  if (!allows_publish(msg.topic, id_) || ticket_ == UINT64_MAX) return abort();
  packet.ticket = ++ticket_;
  sent_ms_ = now;
  pending_ = true;
  return Action::Publish;
}

bool Delivery::acknowledge(std::uint64_t ticket, std::uint64_t now) {
  if (!pending_ || ticket != ticket_) return false;
  if (now < last_ms_ || now - sent_ms_ >= kAckTimeoutMs ||
      ((phase_ == Phase::States || phase_ == Phase::Online) &&
       !fresh(batch_, now, max_age_ms_))) {
    disconnect();
    return false;
  }
  pending_ = false;
  last_ms_ = now;
  switch (phase_) {
    case Phase::InitialOffline: index_ = 0; phase_ = Phase::Discover; break;
    case Phase::Discover:
      if (++index_ == kEntityCount) phase_ = Phase::Idle;
      break;
    case Phase::States:
      if (++index_ == kEntityCount) phase_ = announce_ ? Phase::Online : Phase::Idle;
      break;
    case Phase::Online:
    case Phase::Offline: phase_ = Phase::Idle; break;
    default: disconnect(); return false;
  }
  return true;
}

}  // namespace smartbenchpsu::mqtt
