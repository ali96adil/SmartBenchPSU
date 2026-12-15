#include "mqtt_simulation.hpp"
#include "nvs.h"
#include "nvs_flash.h"
#include "sdkconfig.h"
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <limits>
#include <string_view>

namespace smartbenchpsu::home::simulation {
namespace {
enum class Kind : unsigned char { Voltage, Current, Output, Trip, Reset };
struct Command { Kind kind; char value[32]; };
Command queue[8]{};
std::atomic<unsigned> written{}, read{};
double volts{}, amps{};
bool output{}, initialized{}, latched{}, storage_error{};
constexpr double load_ohms=5.0;  // Synthetic resistive load, never a hardware reading.
constexpr unsigned capacity=12;
enum class Event : unsigned char { Trip=1, Reset=2 };
struct Record { std::uint64_t time{}; Event event{}; };
struct Log {
  std::uint32_t trips{};
  unsigned head{}, count{};
  bool fault{};
  Record records[capacity]{};
} logbook{};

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
bool put(const char* key,const void* data,std::size_t size) {
  nvs_handle_t h{};
  if (open(NVS_READWRITE,&h)!=ESP_OK) return false;
  const bool ok=nvs_set_blob(h,key,data,size)==ESP_OK && nvs_commit(h)==ESP_OK;
  nvs_close(h);
  return ok;
}
bool save_values(double v,double a) {
  static_assert(sizeof(double)==8);
  unsigned char bytes[17]{};
  bytes[0]=1;
  std::memcpy(bytes+1,&v,8); std::memcpy(bytes+9,&a,8);
  return put("sim_v1",bytes,sizeof(bytes));
}
constexpr std::size_t log_bytes=8+capacity*9;
void encode(const Log& l,unsigned char (&b)[log_bytes]) {
  b[0]=1; b[1]=l.fault; b[2]=l.head; b[3]=l.count;
  for (unsigned i=0;i<4;i++) b[4+i]=l.trips>>(8*i);
  for (unsigned i=0;i<capacity;i++) {
    for (unsigned j=0;j<8;j++) b[8+i*9+j]=l.records[i].time>>(8*j);
    b[8+i*9+8]=static_cast<unsigned char>(l.records[i].event);
  }
}
bool decode(const unsigned char (&b)[log_bytes],Log& l) {
  if (b[0]!=1 || b[1]>1 || b[2]>=capacity || b[3]>capacity) return false;
  l.fault=b[1]; l.head=b[2]; l.count=b[3];
  for (unsigned i=0;i<4;i++) l.trips|=std::uint32_t(b[4+i])<<(8*i);
  for (unsigned i=0;i<capacity;i++) {
    for (unsigned j=0;j<8;j++) l.records[i].time|=std::uint64_t(b[8+i*9+j])<<(8*j);
    const auto e=b[8+i*9+8];
    if (e>2) return false;
    l.records[i].event=static_cast<Event>(e);
  }
  for (unsigned i=0;i<l.count;i++) {
    auto e=l.records[(l.head+capacity-1-i)%capacity].event;
    if (e!=Event::Trip && e!=Event::Reset) return false;
  }
  return true;
}
bool record(Event event) {
  Log next=logbook;
  if (event==Event::Trip && next.trips<std::numeric_limits<std::uint32_t>::max()) ++next.trips;
  next.fault=event==Event::Trip;
  const auto now=std::time(nullptr);
  next.records[next.head]={now>=1704067200 ? static_cast<std::uint64_t>(now) : 0,event};
  next.head=(next.head+1)%capacity;
  if (next.count<capacity) ++next.count;
  unsigned char bytes[log_bytes]{};
  encode(next,bytes);
  if (!put("sim_log_v1",bytes,sizeof(bytes))) {
    storage_error=true; latched=true; output=false;
    return false;
  }
  logbook=next; latched=next.fault; storage_error=false;
  return true;
}
bool formatted(int n,std::size_t size) { return n>0 && static_cast<std::size_t>(n)<size; }
struct Entity { const char* component; const char* key; const char* name; const char* field; const char* unit; };
constexpr Entity entities[]={
  {"number","voltage","Simulation voltage","voltage_v","V"},
  {"number","current","Simulation current","current_a","A"},
  {"switch","output","Simulation output","output",""},
  {"sensor","measured_voltage","Simulation measured voltage","measured_voltage_v","V"},
  {"sensor","measured_current","Simulation measured current","measured_current_a","A"},
  {"sensor","power","Simulation power","power_w","W"},
  {"sensor","mode","Simulation mode","mode",""},
  {"sensor","fault","Simulation fault","fault",""},
  {"sensor","fault_count","Simulation fault count","fault_count",""},
  {"button","trip","Simulation trigger fault","",""},
  {"button","reset","Simulation reset fault","",""}
};
static_assert(sizeof(entities)/sizeof(entities[0])==discovery_count);
}

void load() {
  if (initialized) return;
  initialized=true;
  nvs_handle_t h{};
  if (open(NVS_READONLY,&h)!=ESP_OK) { storage_error=true; latched=true; return; }
  unsigned char values[17]{};
  std::size_t n=sizeof(values);
  if (nvs_get_blob(h,"sim_v1",values,&n)==ESP_OK && n==sizeof(values) && values[0]==1) {
    double v{},a{};
    std::memcpy(&v,values+1,8); std::memcpy(&a,values+9,8);
    if (valid(v,a)) { volts=v; amps=a; }
  }
  unsigned char bytes[log_bytes]{};
  n=sizeof(bytes);
  const auto e=nvs_get_blob(h,"sim_log_v1",bytes,&n);
  if (e==ESP_OK) {
    if (n!=sizeof(bytes) || !decode(bytes,logbook)) { logbook={}; storage_error=true; latched=true; }
    else latched=logbook.fault;
  } else if (e!=ESP_ERR_NVS_NOT_FOUND) { storage_error=true; latched=true; }
  nvs_close(h);
}
void disconnect() {
  output=false;
  read.store(written.load(std::memory_order_acquire),std::memory_order_release);
}
void receive(const char* topic,std::size_t topic_len,const char* data,
             std::size_t len,const char* prefix) {
  if (!topic || !data || !prefix || !len || len>=sizeof(Command::value) || std::memchr(data,0,len)) return;
  const std::string_view t(topic,topic_len), p(prefix);
  if (t.size()<=p.size() || t.substr(0,p.size())!=p) return;
  const auto suffix=t.substr(p.size());
  Kind kind;
  if (suffix=="/command/voltage") kind=Kind::Voltage;
  else if (suffix=="/command/current") kind=Kind::Current;
  else if (suffix=="/command/output") kind=Kind::Output;
  else if (suffix=="/command/trip") kind=Kind::Trip;
  else if (suffix=="/command/reset") kind=Kind::Reset;
  else return;
  const auto w=written.load(std::memory_order_relaxed);
  if (w-read.load(std::memory_order_acquire)>=8) return;
  auto& cmd=queue[w%8];
  cmd={}; cmd.kind=kind; std::memcpy(cmd.value,data,len);
  written.store(w+1,std::memory_order_release);
}
void process() {
  auto r=read.load(std::memory_order_relaxed);
  const auto end=written.load(std::memory_order_acquire);
  while (r!=end) {
    const Command cmd=queue[r%8];
    read.store(++r,std::memory_order_release);
    if (cmd.kind==Kind::Trip || cmd.kind==Kind::Reset) {
      if (std::strcmp(cmd.value,"PRESS")) continue;
      output=false;
      if (cmd.kind==Kind::Trip && !latched) record(Event::Trip);
      else if (cmd.kind==Kind::Reset && latched) record(Event::Reset);
      continue;
    }
    if (cmd.kind==Kind::Output) {
      if (!std::strcmp(cmd.value,"OFF")) output=false;
      else if (!std::strcmp(cmd.value,"ON") && !latched && !storage_error && volts>0 && amps>0) output=true;
      continue;
    }
    if (latched || storage_error) continue;
    char* tail=nullptr;
    const double value=std::strtod(cmd.value,&tail);
    if (tail==cmd.value || *tail || !std::isfinite(value)) continue;
    const double v=cmd.kind==Kind::Voltage ? value : volts;
    const double a=cmd.kind==Kind::Current ? value : amps;
    if (!valid(v,a) || (v==volts && a==amps) || !save_values(v,a)) continue;
    volts=v; amps=a;
    if (!volts || !amps) output=false;
  }
}

bool discovery(unsigned i,const char* id,const char* prefix,const char* availability,
               char* topic,std::size_t ts,char* payload,std::size_t ps) {
  if (i>=discovery_count) return false;
  const auto& e=entities[i];
  if (!formatted(std::snprintf(topic,ts,"homeassistant/%s/sbsim_%s_%s/config",e.component,id,e.key),ts))
    return false;
  char extra[512]{};
  if (i<3) {
    if (i<2)
      std::snprintf(extra,sizeof(extra),R"("min":0,"max":%u,"step":%s,"unit_of_measurement":"%s",)",
                    i==0 ? 50 : 5,i==0 ? "0.1" : "0.01",e.unit);
    else std::snprintf(extra,sizeof(extra),R"("payload_on":"ON","payload_off":"OFF","optimistic":false,)");
    char command[160]{};
    if (!formatted(std::snprintf(command,sizeof(command),R"("command_topic":"%s/command/%s","retain":false,)",prefix,e.key),sizeof(command))) return false;
    if (std::strlen(extra)+std::strlen(command)>=sizeof(extra)) return false;
    std::strcat(extra,command);
  } else if (i>=9) {
    if (!formatted(std::snprintf(extra,sizeof(extra),R"("command_topic":"%s/command/%s","payload_press":"PRESS",)",prefix,e.key),sizeof(extra))) return false;
  } else {
    if (*e.unit)
      std::snprintf(extra,sizeof(extra),R"("unit_of_measurement":"%s","state_class":"measurement","expire_after":30,)",e.unit);
    else std::snprintf(extra,sizeof(extra),R"("expire_after":30,)");
    if (i==7) {
      constexpr char attrs[]=R"("json_attributes_topic":"%s/state","json_attributes_template":"{{ {'fault_log': value_json.fault_log} | tojson }}",)";
      char more[192]{};
      if (!formatted(std::snprintf(more,sizeof(more),attrs,prefix),sizeof(more)) ||
          std::strlen(extra)+std::strlen(more)>=sizeof(extra)) return false;
      std::strcat(extra,more);
    }
  }
  char state_field[192]{};
  if (i<9 && !formatted(std::snprintf(state_field,sizeof(state_field),
       R"("state_topic":"%s/state","value_template":"{{ value_json.%s }}",)",prefix,e.field),sizeof(state_field))) return false;
  return formatted(std::snprintf(payload,ps,
      R"({"name":"%s","unique_id":"sbsim_%s_%s","default_entity_id":"%s.sbsim_%s_%s",)"
      R"(%s%s"availability_topic":"%s","device":{"identifiers":["sb_sim_%s"],"name":"SmartBenchPSU Simulation %s"}})",
      e.name,id,e.key,e.component,id,e.key,state_field,extra,availability,id,id),ps);
}
bool state(const char* prefix,char* topic,std::size_t ts,char* payload,std::size_t ps) {
  const bool active=output && !latched && !storage_error;
  const double v=active ? std::fmin(volts,amps*load_ohms) : 0;
  const double a=active ? v/load_ohms : 0;
  const char* mode=latched || storage_error ? "FAULT" : !active ? "OFF" : v<volts ? "CC" : "CV";
  const char* fault=storage_error ? "storage_error" : latched ? "simulated_trip" : "none";
  if (!formatted(std::snprintf(topic,ts,"%s/state",prefix),ts)) return false;
  int n=std::snprintf(payload,ps,
      R"({"source":"simulation","simulation_only":true,"voltage_v":%.3f,"current_a":%.3f,)"
      R"("output":"%s","measured_voltage_v":%.3f,"measured_current_a":%.3f,"power_w":%.3f,)"
      R"("mode":"%s","fault":"%s","fault_count":%lu,"load_ohms":5,"fault_log":[)",
      volts,amps,active ? "ON" : "OFF",v,a,v*a,mode,fault,static_cast<unsigned long>(logbook.trips));
  if (!formatted(n,ps)) return false;
  std::size_t used=n;
  for (unsigned i=0;i<logbook.count;i++) {
    const auto& r=logbook.records[(logbook.head+capacity-1-i)%capacity];
    n=std::snprintf(payload+used,ps-used,R"(%s{"time":%llu,"event":"%s"})",
        i ? "," : "",static_cast<unsigned long long>(r.time),r.event==Event::Trip ? "trip" : "reset");
    if (!formatted(n,ps-used)) return false;
    used+=n;
  }
  n=std::snprintf(payload+used,ps-used,"]}");
  return formatted(n,ps-used);
}
}
