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
  Delivery sender;
  Packet packet;
  Reading live{12000, 265, 3160, OutputReadback::On, 101, true};
  CHECK(!sender.connected("bad/#", 100, 1000));
  CHECK(!sender.connected("bench01", 100, 0));
  CHECK(sender.connected("bench01", 100, 1000));
  CHECK(!sender.connected("other", 100, 1000));
  const auto message = [&]() { return std::string_view(packet.message.payload); };
  for (int i = 0; i < 5; ++i) {
    CHECK(sender.next({}, 100, packet) == Action::Publish);
    CHECK(packet.message.retain);
    if (!i) CHECK(message() == "offline");
    else CHECK(message().find("unique_id") != std::string_view::npos);
    CHECK(allows_publish(packet.message.topic, "bench01"));
    const auto ticket = packet.ticket;
    CHECK(!sender.acknowledge(ticket + 1, 100));
    CHECK(sender.next({}, 100, packet) == Action::Wait && !packet.ticket);
    CHECK(sender.acknowledge(ticket, 100));
    CHECK(!sender.acknowledge(ticket, 100));
  }
  CHECK(sender.next({}, 100, packet) == Action::Wait);
  for (const auto expected : {"12.000", "0.265", "3.160", "ON"}) {
    CHECK(sender.next(live, live.captured_ms, packet) == Action::Publish);
    CHECK(message() == expected && !packet.message.retain);
    CHECK(sender.acknowledge(packet.ticket, live.captured_ms));
    ++live.captured_ms;
    live.milliamps = 999;  // A batch must use just one snapshot.
  }
  CHECK(sender.next(live, 105, packet) == Action::Publish);
  CHECK(message() == "online" && packet.message.retain);
  CHECK(sender.acknowledge(packet.ticket, 105));
  CHECK(sender.next(live, 106, packet) == Action::Wait);
  CHECK(sender.next({}, 107, packet) == Action::Publish && message() == "offline");
  CHECK(sender.acknowledge(packet.ticket, 107));
  live.captured_ms = 1101;
  CHECK(sender.next(live, 1101, packet) == Action::Publish);
  const auto previous = packet.ticket;
  CHECK(sender.next({}, 1102, packet) == Action::AbortConnection && !packet.ticket);
  CHECK(!sender.acknowledge(previous, 1103));
  CHECK(sender.connected("bench01", 1104, 1000));
  CHECK(sender.next(live, 1104, packet) == Action::Publish && message() == "offline");
  CHECK(!sender.acknowledge(previous, 1104));
  CHECK(sender.next(live, 6104, packet) == Action::AbortConnection);
  CHECK(sender.connected("bench01", 7000, 1000));
  CHECK(sender.next({}, 7000, packet) == Action::Publish);
  CHECK(!sender.acknowledge(packet.ticket, 12000));
  CHECK(sender.connected("bench01", 13000, 1000));
  CHECK(sender.next({}, 12999, packet) == Action::AbortConnection);
  for (int interrupt = 0; interrupt < 10; ++interrupt) {
    CHECK(sender.connected("bench01", 14000, 50));
    live.captured_ms = 14001;
    for (int i = 0; i <= interrupt; ++i) {
      CHECK(sender.next(live, 14001, packet) == Action::Publish);
      if (i < interrupt) CHECK(sender.acknowledge(packet.ticket, 14001));
    }
    if (interrupt >= 5) CHECK(!sender.acknowledge(packet.ticket, 14052));
    sender.disconnect();
    CHECK(sender.next(live, 14053, packet) == Action::AbortConnection);
    CHECK(!packet.ticket && message().empty());
  }
  PublishSchedule schedule;
  Reading observed{12000, 265, 3160, OutputReadback::On, 10, true};
  auto poll = [&](std::uint64_t now) { return schedule.poll(observed, now, 2000); };
  CHECK(poll(10) == PublishPlan::None);
  schedule.connected(10);
  CHECK(poll(10) == PublishPlan::Offline);
  CHECK(poll(11) == PublishPlan::None);
  observed.captured_ms = 12;
  CHECK(poll(12) == PublishPlan::StateThenOnline);
  observed.captured_ms = 1011;
  CHECK(poll(1011) == PublishPlan::None);
  CHECK(poll(1012) == PublishPlan::State);
  observed.output = OutputReadback::Unknown;
  CHECK(poll(1013) == PublishPlan::Offline);
  CHECK(poll(1014) == PublishPlan::None);
  observed.output = OutputReadback::Off;
  CHECK(poll(2012) == PublishPlan::None);
  observed.captured_ms = 2013;
  CHECK(poll(2013) == PublishPlan::StateThenOnline);
  CHECK(poll(4013) == PublishPlan::None);
  CHECK(poll(4014) == PublishPlan::Offline);
  schedule.disconnect();
  CHECK(poll(4015) == PublishPlan::None);
  schedule.connected(4016);
  CHECK(poll(4016) == PublishPlan::Offline);
  observed.captured_ms = 4015;
  CHECK(poll(4017) == PublishPlan::None);
  observed.captured_ms = 4018;
  CHECK(poll(4018) == PublishPlan::StateThenOnline);
  CHECK(poll(4017) == PublishPlan::Offline);
  CHECK(poll(5000) == PublishPlan::None);

  Publication publication{};
  Reading sample{12000, 265, 3160, OutputReadback::Off, 100, true};
  const auto prepare = [&](Entity entity, std::uint64_t now = 110) {
    return prepare_publication(entity, "bench01", sample, now, 10, publication);
  };
  const auto payload = [&]() { return std::string_view(publication.payload); };
  CHECK(prepare_last_will("bench01", publication));
  CHECK(payload() == "offline" && publication.retain);
  CHECK(prepare(Entity::Availability));
  CHECK(payload() == "online" && publication.retain);
  CHECK(prepare(Entity::Voltage) && payload() == "12.000");
  CHECK(!publication.retain && allows_publish(publication.topic, "bench01"));
  CHECK(prepare(Entity::Current) && payload() == "0.265");
  CHECK(prepare(Entity::Power) && payload() == "3.160");
  CHECK(prepare(Entity::OutputState) && payload() == "OFF");
  sample.output = OutputReadback::On;
  CHECK(prepare(Entity::OutputState) && payload() == "ON");
  CHECK(!prepare(Entity::OutputState, 111));
  CHECK(payload().empty() && publication.topic[0] == 0 && !publication.retain);
  CHECK(prepare(Entity::Availability, 111) && payload() == "offline");
  CHECK(prepare(Entity::Availability, 99) && payload() == "offline");
  sample.millivolts = UINT32_MAX;
  CHECK(prepare(Entity::Voltage) && payload() == "4294967.295");
  sample.output = OutputReadback::Unknown;
  CHECK(!prepare(Entity::OutputState));
  CHECK(prepare(Entity::Availability) && payload() == "offline");
  sample.output = OutputReadback::On;
  sample.valid = false;
  CHECK(!prepare(Entity::Current));
  CHECK(!prepare_last_will("x/#", publication));
  CHECK(payload().empty());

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

  Discovery config{};
  constexpr auto longest = "abcde12345abcde12345abcde12345ab";
  for (const auto entity : discovery_entities) {
    CHECK(prepare_discovery(entity, longest, config));
    CHECK(config.retain && allows_publish(config.topic, longest));
    CHECK(std::string_view(config.payload).find("command_topic") == std::string_view::npos);
    std::cout << config.payload << '\n';
  }
  CHECK(!prepare_discovery(Entity::Availability, longest, config));
  CHECK(!config.retain && !config.payload[0] && !config.topic[0]);
  CHECK(!prepare_discovery(Entity::Voltage, "x\"y", config));
  CHECK(!prepare_discovery(Entity::Voltage, "simulator", config));
  CHECK(!allows_publish("smartbenchpsu/simulator/availability", "simulator"));
  std::cout << "MQTT topic policy checks PASS" << std::endl;
  return 0;
}
