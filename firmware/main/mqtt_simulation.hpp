#pragma once
#include <cstddef>

namespace smartbenchpsu::home::simulation {
// Software state only. MQTT callback produces commands; the home task owns state.
void receive(const char* topic, std::size_t topic_len, const char* data,
             std::size_t data_len, const char* prefix);
void load();
void disconnect();
void process();
bool discovery(unsigned index, const char* id, const char* prefix,
               const char* availability, char* topic, std::size_t topic_size,
               char* payload, std::size_t payload_size);
bool state(const char* prefix, char* topic, std::size_t topic_size,
           char* payload, std::size_t payload_size);
constexpr unsigned discovery_count=3;
}
