#include <cassert>
#include <cstring>
#include <cstdint>
#include <iostream>
#include <string>
#include <fstream>
#include <iterator>
using esp_event_base_t = const char*;
using nvs_handle_t = int;
enum { ESP_OK, NVS_READONLY, MQTT_EVENT_CONNECTED, MQTT_EVENT_PUBLISHED, MQTT_EVENT_ERROR,
       MQTT_EVENT_DISCONNECTED, MQTT_EVENT_ANY, MQTT_TRANSPORT_OVER_SSL };
struct Event { int msg_id; };
using esp_mqtt_event_handle_t=Event*;
using esp_mqtt_client_handle_t=void*;
struct esp_mqtt_client_config_t {
  struct {
    struct {const char* hostname; int port, transport;} address;
    struct {const char* certificate;} verification;
  } broker;
  struct {const char* client_id; const char* username; struct {const char* password;} authentication;} credentials;
  struct {struct {const char* topic; const char* msg; int qos,retain;} last_will; int keepalive;} session;
  struct {bool disable_auto_reconnect;int timeout_ms;} network;
};
using esp_sntp_config_t=const char*;
#define ESP_NETIF_SNTP_DEFAULT_CONFIG(name) name
static int clocks, starts, sent, destroyed, offline_sent;
static bool confirm=true;
static std::string bytes;
using Callback=void(*)(void*,esp_event_base_t,std::int32_t,void*);
static Callback callback;
int esp_netif_sntp_init(const char** host) { assert(!std::strcmp(*host,"time.home")); ++clocks; return 0; }
void esp_netif_sntp_deinit() { --clocks; }
int nvs_open(const char* name,int,int*) { assert(!std::strcmp(name,"sb_home")); return 0; }
static bool partition_ready=true;
int nvs_flash_init_partition(const char* name) {
  assert(!std::strcmp(name,"mqttnvs")); return partition_ready ? 0 : -1;
}
int nvs_open_from_partition(const char* partition,const char* name,int,int*) {
  assert(!std::strcmp(partition,"mqttnvs") && !std::strcmp(name,"sb_home")); return 0;
}
void nvs_close(int) {}
int nvs_get_blob(int,const char* key,void* data,std::size_t* n) {
  assert(!std::strcmp(key,"mqtt_v1") && *n>=bytes.size());
  *n=bytes.size();
  std::memcpy(data,bytes.data(),*n);
  return 0;
}
void* esp_mqtt_client_init(const esp_mqtt_client_config_t* cfg) {
  assert(cfg->broker.address.transport==MQTT_TRANSPORT_OVER_SSL);
  assert(cfg->broker.address.port==8883 && !std::strcmp(cfg->broker.address.hostname,"mqtt.home"));
  assert(cfg->broker.verification.certificate && cfg->network.disable_auto_reconnect);
  assert(!std::strcmp(cfg->credentials.authentication.password,"test-only"));
  assert(!std::strcmp(cfg->session.last_will.msg,"offline") && cfg->session.last_will.retain);
  assert(!std::strcmp(cfg->session.last_will.topic,"smartbenchpsu/diag/bench/availability"));
  return &starts;
}
int esp_mqtt_client_register_event(void*,int,Callback fn,void*) { callback=fn; return 0; }
int esp_mqtt_client_start(void*) { ++starts; callback(nullptr,nullptr,MQTT_EVENT_CONNECTED,nullptr); return 0; }
int esp_mqtt_client_destroy(void*) { ++destroyed; return 0; }
int esp_mqtt_client_publish(void*,const char* topic,const char* data,int,int qos,int retain) {
  assert(!std::strcmp(topic,"smartbenchpsu/diag/bench/availability"));
  assert(!std::strcmp(data,"offline") && qos==1 && retain==1);
  return ++offline_sent;
}
int esp_mqtt_client_enqueue(void*,const char* topic,const char* data,int,int qos,int retain,bool) {
  assert(qos==1);
  std::cout<<topic<<'\t'<<data<<'\t'<<retain<<'\n';
  Event e{++sent};
  if (confirm) callback(nullptr,nullptr,MQTT_EVENT_PUBLISHED,&e);
  return sent;
}
#include "direct_mqtt.cpp"
int main() {
  using namespace smartbenchpsu::home;
#ifdef CONFIG_SB_MQTT_SEPARATE_NVS
  partition_ready=false;
  assert(!direct::load());
  partition_ready=true;
#endif
  bytes="broken";
  auto run=[](unsigned n) { direct::tick(true,{n,70000,50000,0,1}); };
  run(0);
  assert(!starts);
  bytes.assign(std::istreambuf_iterator<char>(std::cin),{});
  assert(bytes.size()==3559);
  run(59);
  assert(!starts);
  for(unsigned i=60;i<=70;++i) run(i);
  assert(sent==9 && starts==1 && !std::strcmp(direct::phase(),"publishing"));
  run(73);
  run(74);
  assert(sent==10);  // Only state is sent after the initial online announcement.
  confirm=false;
  run(77);
  assert(sent==11);
  run(85);
  assert(destroyed==1 && offline_sent==1 && !std::strcmp(direct::phase(),"retry"));
  run(94);
  assert(starts==1);
  run(95);
  assert(starts==2);
  run(96);
  callback(nullptr,nullptr,MQTT_EVENT_DISCONNECTED,nullptr);
  run(97);
  assert(destroyed==2 && sent==12);
  direct::tick(false,{});
  assert(!clocks);
}
