// Only the private loopback broker launched by test_mqtt_broker.sh is used.
// Keep the test subscriber separate from the publish-only device client.
#include "smartbenchpsu/mqtt_policy.hpp"
#include <mosquitto.h>

#include <cassert>
#include <chrono>
#include <cstring>
#include <iostream>
#include <string>
#include <vector>

using namespace smartbenchpsu::mqtt;
using Clock = std::chrono::steady_clock;

struct Peer {
  mosquitto* client;
  bool connected{};
  bool subscribed{};
  int acknowledged{};
  std::vector<std::pair<std::string, std::string>> received;

  Peer() : client(mosquitto_new(nullptr, true, this)) {
    assert(client);
    mosquitto_connect_callback_set(client, [](mosquitto*, void* p, int code) {
      assert(code == 0);
      static_cast<Peer*>(p)->connected = true;
    });
    mosquitto_publish_callback_set(client, [](mosquitto*, void* p, int mid) {
      static_cast<Peer*>(p)->acknowledged = mid;
    });
    mosquitto_subscribe_callback_set(client, [](mosquitto*, void* p, int, int n, const int* qos) {
      assert(n == 1 && qos[0] == 1);
      static_cast<Peer*>(p)->subscribed = true;
    });
    mosquitto_message_callback_set(client, [](mosquitto*, void* p, const mosquitto_message* msg) {
      assert(msg->payloadlen > 0);
      static_cast<Peer*>(p)->received.emplace_back(msg->topic,
          std::string(static_cast<const char*>(msg->payload), msg->payloadlen));
    });
  }
  ~Peer() { mosquitto_destroy(client); }
  Peer(const Peer&) = delete;
  Peer& operator=(const Peer&) = delete;

  template <typename Condition>
  void wait(Condition done) {
    const auto deadline = Clock::now() + std::chrono::seconds(4);
    while (!done()) {
      assert(Clock::now() < deadline);
      assert(mosquitto_loop(client, 20, 1) == MOSQ_ERR_SUCCESS);
    }
  }
  void connect() {
    assert(mosquitto_connect(client, "127.0.0.1", 28883, 15) == MOSQ_ERR_SUCCESS);
    wait([&] { return connected; });
  }
  void observe(const char* topic) {
    assert(mosquitto_subscribe(client, nullptr, topic, 1) == MOSQ_ERR_SUCCESS);
    wait([&] { return subscribed; });
  }
};

void exercise() {
  Peer observer;
  observer.connect();
  observer.observe("#");
  constexpr char id[] = "ci_fixture";
  Publication will{};
  assert(prepare_last_will(id, will));
  {
    Peer device;
    assert(mosquitto_will_set(device.client, will.topic, std::strlen(will.payload),
                             will.payload, 1, will.retain) == MOSQ_ERR_SUCCESS);
    device.connect();
    Delivery delivery;
    const auto start = Clock::now();
    auto now = [&]() -> std::uint64_t {
      return std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - start).count() + 1;
    };
    assert(delivery.connected(id, 0, 10000));
    Reading sample{12000, 265, 3160, OutputReadback::Off, now(), true};
    for (unsigned i = 0; i < 10; ++i) {
      Packet packet{};
      assert(delivery.next(sample, now(), packet) == Action::Publish);
      const auto& msg = packet.message;
      int mid = 0;
      device.acknowledged = 0;
      assert(mosquitto_publish(device.client, &mid, msg.topic, std::strlen(msg.payload),
                               msg.payload, 1, msg.retain) == MOSQ_ERR_SUCCESS);
      assert(mid > 0);
      device.wait([&] { return device.acknowledged == mid; });
      assert(delivery.acknowledge(packet.ticket, now()));
      observer.wait([&] { return observer.received.size() > i; });
      const auto& actual = observer.received[i];
      assert(actual.first == msg.topic && actual.second == msg.payload);
      if (!i) assert(actual.second == "offline");
      if (i == 9) assert(actual.second == "online");
    }
    // Destroy the socket without MQTT DISCONNECT so the broker emits the will.
  }
  observer.wait([&] { return observer.received.size() >= 11; });
  assert(observer.received[10].first == will.topic && observer.received[10].second == "offline");
  Peer late;
  late.connect();
  late.observe(will.topic);
  late.wait([&] { return !late.received.empty(); });
  assert(late.received.front().second == "offline");
}

int main() {
  assert(mosquitto_lib_init() == MOSQ_ERR_SUCCESS);
  exercise();
  assert(mosquitto_lib_cleanup() == MOSQ_ERR_SUCCESS);
  std::cout << "Loopback QoS 1 discovery, states, availability and retained will passed\n";
}
