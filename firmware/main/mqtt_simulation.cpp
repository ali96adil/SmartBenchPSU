#include "mqtt_simulation.hpp"
#include "nvs.h"
#include "nvs_flash.h"
#include "sdkconfig.h"
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace smartbenchpsu::home::simulation {
namespace {
enum class Kind : unsigned char { Voltage, Current, Output };
struct Command { Kind kind; char value[32]; };
// Single producer (MQTT event task), single consumer (home task).
Command queue[8]{};
std::atomic<unsigned> written{}, read{};
double volts{}, amps{};
bool output{}, initialized{};

bool valid(double v,double a) {
  return std::isfinite(v) && std::isfinite(a) && v>=0 && v<=50 &&
         a>=0 && a<=5 && v*a<=250;
}
esp_err_t open(nvs_open_mode_t mode,nvs_handle_t* h) {
#ifdef CONFIG_SB_MQTT_SEPARATE_NVS
  if (nvs_flash_init_partition("mqttnvs")!=ESP_OK) return ESP_FAIL;
  return nvs_open_from_partition("mqttnvs","sb_home",mode,h);
#else
  return nvs_open("sb_home",mode,h);
#endif
}
bool save(double v,double a) {
  nvs_handle_t h{};
  if (open(NVS_READWRITE,&h)!=ESP_OK) return false;
  // Explicit fields avoid persisting compiler padding.
  unsigned char bytes[17]{};
  bytes[0]=1;
  std::memcpy(bytes+1,&v,8);
  std::memcpy(bytes+9,&a,8);
  const bool ok=nvs_set_blob(h,"sim_v1",bytes,sizeof(bytes))==ESP_OK &&
                nvs_commit(h)==ESP_OK;
  nvs_close(h);
  return ok;
}
bool formatted(int n,std::size_t size) { return n>0 && static_cast<std::size_t>(n)<size; }
}

void load() {
  if (initialized) return;
  initialized=true;
  nvs_handle_t h{};
  if (open(NVS_READONLY,&h)!=ESP_OK) return;
  unsigned char bytes[17]{};
  std::size_t n=sizeof(bytes);
  if (nvs_get_blob(h,"sim_v1",bytes,&n)==ESP_OK && n==sizeof(bytes) && bytes[0]==1) {
    double v{},a{};
    std::memcpy(&v,bytes+1,8); std::memcpy(&a,bytes+9,8);
    if (valid(v,a)) { volts=v; amps=a; }
  }
  nvs_close(h);
}
void disconnect() {
  output=false;
  read.store(written.load(std::memory_order_acquire),std::memory_order_release);
}
void receive(const char* topic,std::size_t topic_len,const char* data,
             std::size_t len,const char* prefix) {
  if (!topic || !data || !prefix || !len || len>=sizeof(Command::value)) return;
  const auto plen=std::strlen(prefix);
  if (topic_len<=plen || std::memcmp(topic,prefix,plen)) return;
  const char* suffix=topic+plen;
  const auto size=topic_len-plen;
  Kind kind;
  if (size==16 && !std::memcmp(suffix,"/command/voltage",16)) kind=Kind::Voltage;
  else if (size==16 && !std::memcmp(suffix,"/command/current",16)) kind=Kind::Current;
  else if (size==15 && !std::memcmp(suffix,"/command/output",15)) kind=Kind::Output;
  else return;
  const auto w=written.load(std::memory_order_relaxed);
  if (w-read.load(std::memory_order_acquire)>=8) return;
  auto& cmd=queue[w%8];
  cmd={}; cmd.kind=kind;
  if (std::memchr(data,0,len)) return;
  std::memcpy(cmd.value,data,len);
  written.store(w+1,std::memory_order_release);
}
void process() {
  auto r=read.load(std::memory_order_relaxed);
  const auto end=written.load(std::memory_order_acquire);
  while (r!=end) {
    const Command cmd=queue[r%8];
    read.store(++r,std::memory_order_release);
    if (cmd.kind==Kind::Output) {
      if (!std::strcmp(cmd.value,"OFF")) output=false;
      else if (!std::strcmp(cmd.value,"ON") && volts>0 && amps>0) output=true;
      continue;
    }
    char* tail=nullptr;
    const double value=std::strtod(cmd.value,&tail);
    if (tail==cmd.value || *tail || !std::isfinite(value)) continue;
    const double v=cmd.kind==Kind::Voltage ? value : volts;
    const double a=cmd.kind==Kind::Current ? value : amps;
    if (!valid(v,a) || (v==volts && a==amps) || !save(v,a)) continue;
    volts=v; amps=a;
    if (!volts || !amps) output=false;
  }
}

bool discovery(unsigned i,const char* id,const char* prefix,const char* availability,
               char* topic,std::size_t ts,char* payload,std::size_t ps) {
  if (i>=discovery_count) return false;
  const char* key=i==0 ? "voltage" : i==1 ? "current" : "output";
  const char* name=i==0 ? "Simulation voltage" : i==1 ? "Simulation current" : "Simulation output";
  const char* component=i==2 ? "switch" : "number";
  if (!formatted(std::snprintf(topic,ts,"homeassistant/%s/sbsim_%s_%s/config",component,id,key),ts))
    return false;
  char extra[160]{};
  if (i<2) {
    std::snprintf(extra,sizeof(extra),R"("min":0,"max":%u,"step":%s,"unit_of_measurement":"%s",)",
                  i==0 ? 50 : 5,i==0 ? "0.1" : "0.01",i==0 ? "V" : "A");
  } else {
    std::snprintf(extra,sizeof(extra),R"("payload_on":"ON","payload_off":"OFF","optimistic":false,)");
  }
  return formatted(std::snprintf(payload,ps,
      R"({"name":"%s","unique_id":"sbsim_%s_%s","default_entity_id":"%s.sbsim_%s_%s",)"
      R"("state_topic":"%s/state","command_topic":"%s/command/%s",)"
      R"("value_template":"{{ value_json.%s }}","availability_topic":"%s",)"
      R"(%s"retain":false,"device":{"identifiers":["sb_sim_%s"],"name":"SmartBenchPSU Simulation %s"}})",
      name,id,key,component,id,key,prefix,prefix,key,
      i==0 ? "voltage_v" : i==1 ? "current_a" : "output",availability,extra,id,id),ps);
}
bool state(const char* prefix,char* topic,std::size_t ts,char* payload,std::size_t ps) {
  return formatted(std::snprintf(topic,ts,"%s/state",prefix),ts) &&
         formatted(std::snprintf(payload,ps,
           R"({"source":"simulation","simulation_only":true,"voltage_v":%.3f,"current_a":%.3f,"output":"%s"})",
           volts,amps,output ? "ON" : "OFF"),ps);
}
}
