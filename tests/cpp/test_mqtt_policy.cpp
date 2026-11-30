#include "smartbenchpsu/mqtt_policy.hpp"

#include <iostream>

using namespace smartbenchpsu::mqtt;

#define CHECK(condition)                                                       \
  do {                                                                         \
    if (!(condition)) {                                                        \
      std::cerr << "CHECK failed at line " << __LINE__ << ": " #condition     \
                << std::endl;                                                  \
      return 1;                                                                \
    }                                                                          \
  } while (false)

int main() {
  CHECK(valid_device_id("bench_01-a"));
  CHECK(!valid_device_id(""));
  CHECK(!valid_device_id("../control"));
  CHECK(!valid_device_id("DEVICE"));
  CHECK(!valid_device_id("space id"));
  CHECK(!valid_device_id("abcdefghijklmnopqrstuvwxyz1234567"));

  char topic[kMaxTopicBytes]{};
  CHECK(build_state_topic(Entity::Voltage, "bench01", topic, sizeof(topic)));
  CHECK(std::string_view(topic) ==
        "smartbenchpsu/bench01/telemetry/voltage");
  CHECK(allows_publish(topic, "bench01"));
  CHECK(!allows_publish("smartbenchpsu/bench01/command", "bench01"));
  CHECK(!allows_publish("smartbenchpsu/other/telemetry/voltage", "bench01"));
  CHECK(!allows_publish("smartbenchpsu/bench01/telemetry/voltage/extra",
                        "bench01"));
  CHECK(!allows_subscribe("smartbenchpsu/bench01/command", "bench01"));

  CHECK(build_state_topic(Entity::Availability, "bench01", topic,
                          sizeof(topic)));
  CHECK(std::string_view(topic) == "smartbenchpsu/bench01/availability");
  CHECK(allows_publish(topic, "bench01"));
  constexpr Entity discovery_entities[] = {Entity::Voltage, Entity::Current,
                                               Entity::Power, Entity::OutputState};
  for (const Entity entity : discovery_entities) {
    CHECK(build_discovery_topic(entity, "bench01", topic, sizeof(topic)));
    CHECK(allows_publish(topic, "bench01"));
  }
  CHECK(std::string_view(topic) ==
        "homeassistant/binary_sensor/smartbenchpsu_bench01_output/config");
  CHECK(!build_discovery_topic(Entity::Availability, "bench01", topic,
                               sizeof(topic)));
  CHECK(!allows_publish("homeassistant/sensor/smartbenchpsu_bench01_command/config",
                        "bench01"));
  char short_buffer[8]{};
  CHECK(!build_state_topic(Entity::Voltage, "bench01", short_buffer,
                           sizeof(short_buffer)));
  CHECK(!build_state_topic(Entity::Voltage, "../x", topic, sizeof(topic)));

  std::cout << "MQTT topic policy checks PASS" << std::endl;
  return 0;
}
