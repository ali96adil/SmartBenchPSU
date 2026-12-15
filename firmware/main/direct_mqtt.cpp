#include "direct_mqtt.hpp"
#include "mqtt_profile.hpp"
#include "mqtt_client.h"
#include "esp_netif_sntp.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "sdkconfig.h"
#include <atomic>
#include <cstring>
#include <ctime>
#ifdef CONFIG_SB_MQTT_SIMULATION
#include "mqtt_simulation.hpp"
#endif

#ifndef CONFIG_MBEDTLS_HAVE_TIME_DATE
#error "Direct MQTT requires X.509 certificate date verification"
#endif

namespace smartbenchpsu::home::direct {
namespace {
ProfileData profile{};
esp_mqtt_client_handle_t client{};
std::atomic<bool> connected{}, failed{};
std::atomic<int> ack{};
bool loaded{}, clock_started{}, announced{};
std::atomic<bool> reload_requested{};
std::atomic<const char*> state_name{"offline"};
int pending{};
unsigned index{};
std::uint64_t deadline{}, retry{}, next_sample{};
char state[96]{}, availability[96]{}, client_id[64]{};
#ifdef CONFIG_SB_MQTT_SIMULATION
char sim_prefix[96]{};
std::atomic<bool> accept_commands{};
std::atomic<int> sub_ack{};
int sub_id{};
bool subscribed{};
#endif

template<std::size_t N>
bool field(const char (&s)[N], const char* permitted=nullptr) {
  const auto* end=static_cast<const char*>(std::memchr(s,0,N));
  if (!end || end==s) return false;
  for (auto p=s;p<end;++p)
    if (permitted ? !std::strchr(permitted,*p) : (*p<32 || *p>126)) return false;
  return true;
}

bool load() {
  nvs_handle_t h{};
#ifdef CONFIG_SB_MQTT_SEPARATE_NVS
  if (nvs_flash_init_partition("mqttnvs")!=ESP_OK ||
      nvs_open_from_partition("mqttnvs","sb_home",NVS_READONLY,&h)!=ESP_OK) return false;
#else
  if (nvs_open("sb_home",NVS_READONLY,&h)!=ESP_OK) return false;
#endif
  std::size_t size=sizeof(profile);
  const auto result=nvs_get_blob(h,"mqtt_v1",&profile,&size);
  nvs_close(h);
  constexpr auto dns="abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.-";
  return result==ESP_OK && size==sizeof(profile) && profile.version==1 &&
         (profile.high || profile.low) && field(profile.host,dns) && field(profile.clock,dns) &&
         field(profile.id,"abcdefghijklmnopqrstuvwxyz0123456789_") &&
         field(profile.user) && field(profile.password) && !profile.ca[sizeof(profile.ca)-1] &&
         !std::strncmp(profile.ca,"-----BEGIN CERTIFICATE-----",27) &&
         std::strstr(profile.ca,"-----END CERTIFICATE-----");
}

void event(void*,esp_event_base_t,std::int32_t id,void* data) {
#ifdef CONFIG_SB_MQTT_SIMULATION
  if (id==MQTT_EVENT_SUBSCRIBED && data)
    sub_ack.store(static_cast<esp_mqtt_event_handle_t>(data)->msg_id);
  else if (id==MQTT_EVENT_DATA && data && accept_commands.load()) {
    const auto e=static_cast<esp_mqtt_event_handle_t>(data);
    if (!e->retain && e->current_data_offset==0 && e->data_len>0 &&
        e->data_len==e->total_data_len && e->topic_len>0)
      simulation::receive(e->topic,e->topic_len,e->data,e->data_len,sim_prefix);
  }
#endif
  if (id==MQTT_EVENT_CONNECTED) connected.store(true);
  else if (id==MQTT_EVENT_PUBLISHED && data)
    ack.store(static_cast<esp_mqtt_event_handle_t>(data)->msg_id);
  else if (id==MQTT_EVENT_DISCONNECTED) {
#ifdef CONFIG_SB_MQTT_SIMULATION
    accept_commands.store(false);
#endif
    connected.store(false); failed.store(true);
  }
  else if (id==MQTT_EVENT_ERROR) failed.store(true);
}

bool start() {
#ifdef CONFIG_SB_MQTT_SIMULATION
  std::snprintf(sim_prefix,sizeof(sim_prefix),"smartbenchpsu/simulation/%s",profile.id);
#endif
  std::snprintf(client_id,sizeof(client_id),"sbdiag_%s",profile.id);
  std::snprintf(state,sizeof(state),"smartbenchpsu/diag/%s/state",profile.id);
  std::snprintf(availability,sizeof(availability),"smartbenchpsu/diag/%s/availability",profile.id);
  esp_mqtt_client_config_t c{};
  c.broker.address.hostname=profile.host;
  c.broker.address.port=profile.high*256+profile.low;
  c.broker.address.transport=MQTT_TRANSPORT_OVER_SSL;
  c.broker.verification.certificate=profile.ca;
  c.credentials.client_id=client_id;
  c.credentials.username=profile.user;
  c.credentials.authentication.password=profile.password;
  c.session.last_will.topic=availability;
  c.session.last_will.msg="offline";
  c.session.last_will.qos=1;
  c.session.last_will.retain=1;
  c.session.keepalive=15;
  c.network.disable_auto_reconnect=true;
  c.network.timeout_ms=4000;
#ifdef CONFIG_SB_MQTT_SIMULATION
  c.buffer.size=4096;
#endif
  client=esp_mqtt_client_init(&c);
  return client && esp_mqtt_client_register_event(client,MQTT_EVENT_ANY,event,nullptr)==ESP_OK &&
         esp_mqtt_client_start(client)==ESP_OK;
}

void stop() {
#ifdef CONFIG_SB_MQTT_SIMULATION
  accept_commands.store(false);
#endif
  if (client) {
    // ESP-IDF sends a graceful DISCONNECT on stop, suppressing the will.
    // Send retained offline first when the connection is still usable.
    if (connected.load()) esp_mqtt_client_publish(client,availability,"offline",0,1,1);
    if (esp_mqtt_client_destroy(client)!=ESP_OK) { failed.store(true); return; }
    client=nullptr;
  }
  connected.store(false);
  failed.store(false);
  ack.store(0);
  index=0;
  pending=0;
  next_sample=0;
  announced=false;
#ifdef CONFIG_SB_MQTT_SIMULATION
  sub_id=0; subscribed=false; sub_ack.store(0);
  simulation::disconnect();
#endif
}

struct Sensor { const char* key; const char* name; const char* unit; };
constexpr Sensor sensors[]={
  {"uptime_s","Uptime","s"},{"free_heap_bytes","Free memory","B"},
  {"min_heap_bytes","Minimum free memory","B"},{"station_restarts","WiFi restarts",""},
  {"boot_image","Boot image",""},{"settings","Settings",""}
};
constexpr unsigned count=sizeof(sensors)/sizeof(sensors[0]);
#ifdef CONFIG_SB_MQTT_SIMULATION
constexpr unsigned configs=count+simulation::discovery_count;
constexpr unsigned online_index=configs+3;
#else
constexpr unsigned configs=count;
constexpr unsigned online_index=configs+2;
#endif
int publish(Metrics m) {
  // Only the home task publishes. Keep the history payload off its stack.
  static char topic[160]{}, buffer[3072]{};
  const char* destination=availability;
  const char* payload="offline";
  bool retain=true;
  if (index && index<=count) {
    const auto& sensor=sensors[index-1];
    char uid[100]{};
    std::snprintf(uid,sizeof(uid),"%s_%s",client_id,sensor.key);
    std::snprintf(topic,sizeof(topic),"homeassistant/sensor/%s/config",uid);
    char unit[64]{};
    if (*sensor.unit) std::snprintf(unit,sizeof(unit),R"("unit_of_measurement":"%s",)",sensor.unit);
    const int n=std::snprintf(buffer,sizeof(buffer),
        R"({"name":"%s","unique_id":"%s","default_entity_id":"sensor.%s",)"
        R"("state_topic":"%s","availability_topic":"%s","expire_after":30,)"
        R"("value_template":"{{ value_json.%s }}",%s"device":{"identifiers":["%s"],"name":"SmartBenchPSU %s"}})",
        sensor.name,uid,uid,state,availability,sensor.key,unit,client_id,profile.id);
    if (n<=0 || static_cast<std::size_t>(n)>=sizeof(buffer)) return -1;
    destination=topic;
    payload=buffer;
#ifdef CONFIG_SB_MQTT_SIMULATION
  } else if (index>count && index<=configs) {
    if (!simulation::discovery(index-count-1,profile.id,sim_prefix,availability,
                               topic,sizeof(topic),buffer,sizeof(buffer))) return -1;
    destination=topic; payload=buffer;
  } else if (index==configs+2) {
    if (!simulation::state(sim_prefix,topic,sizeof(topic),buffer,sizeof(buffer))) return -1;
    destination=topic; payload=buffer; retain=false;
#endif
  } else if (index==configs+1) {
    if (status(false,m,buffer,sizeof(buffer)).empty()) return -1;
    destination=state;
    payload=buffer;
    retain=false;
  } else if (index==online_index) {
    payload="online";
  }
  return esp_mqtt_client_enqueue(client,destination,payload,0,1,retain,true);
}
}  // namespace

const char* phase() { return state_name.load(); }
void request_reload() { reload_requested.store(true); }

void tick(bool station, Metrics m) {
  const auto now=m.uptime_s;
  if (reload_requested.exchange(false)) {
    stop();
    if (client) { reload_requested.store(true); state_name.store("retry"); return; }
    if (clock_started) esp_netif_sntp_deinit();
    clock_started=false; loaded=false; retry=0;
    std::memset(&profile,0,sizeof(profile));
  }
  if (!station) {
    state_name.store("offline");
    stop();
    if (clock_started) esp_netif_sntp_deinit();
    clock_started=false;
    retry=0;
    return;
  }
  if (now<retry) return;
  if (!loaded) {
    loaded=load();
    if (!loaded) { state_name.store("profile_missing_or_invalid"); std::memset(&profile,0,sizeof(profile)); retry=now+60; return; }
  }
#ifdef CONFIG_SB_MQTT_SIMULATION
  simulation::load();
#endif
  if (!clock_started) {
    state_name.store("waiting_clock");
    esp_sntp_config_t cfg=ESP_NETIF_SNTP_DEFAULT_CONFIG(profile.clock);
    if (esp_netif_sntp_init(&cfg)!=ESP_OK) { retry=now+30; return; }
    clock_started=true;
  }
  bool waiting=client && (!connected.load() || pending);
#ifdef CONFIG_SB_MQTT_SIMULATION
  waiting=waiting || (client && sub_id && !subscribed);
#endif
  if (failed.load() || (waiting && now>=deadline)) {
    state_name.store("retry");
    stop();
    retry=now+10;
    return;
  }
  if (!client) {
    if (std::time(nullptr)<1704067200) return;
    state_name.store("connecting");
    deadline=now+20;
    if (!start()) { state_name.store("retry"); stop(); retry=now+10; }
    return;
  }
  if (!connected.load()) return;
#ifdef CONFIG_SB_MQTT_SIMULATION
  if (!subscribed) {
    if (!sub_id) {
      char filter[128]{};
      std::snprintf(filter,sizeof(filter),"%s/command/+",sim_prefix);
      sub_id=esp_mqtt_client_subscribe(client,filter,1);
      deadline=now+8;
      if (sub_id<=0) { sub_id=0; failed.store(true); }
      return;
    }
    if (sub_ack.exchange(0)!=sub_id) return;
    subscribed=true;
  }
  if (announced) simulation::process();
#endif
  if (pending) {
    if (ack.exchange(0)!=pending) return;
    pending=0;
#ifdef CONFIG_SB_MQTT_SIMULATION
    if (index==configs+2 && announced) {
      index=configs+1;
      next_sample=now+3;
    } else
#else
    if (index==configs+1 && announced) {
      next_sample=now+3;
    } else
#endif
    if (index==online_index) {
      announced=true;
      state_name.store("publishing");
      index=configs+1;
#ifdef CONFIG_SB_MQTT_SIMULATION
      accept_commands.store(true);
#endif
      next_sample=now+3;
    } else {
      ++index;
    }
  }
  if (now<next_sample) return;
  pending=publish(m);
  deadline=now+8;
  if (pending<=0) { state_name.store("retry"); stop(); retry=now+10; }
}
}  // namespace smartbenchpsu::home::direct
