#include "direct_mqtt.hpp"
#include "mqtt_settings.hpp"
#include "mqtt_profile.hpp"
#include "cJSON.h"
#include "mbedtls/x509_crt.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "sdkconfig.h"
#include <arpa/inet.h>
#include <cstdlib>
#include <new>
#include <cstring>
#include <cstdio>

namespace smartbenchpsu::home::direct {
namespace {
void wipe(void* p, size_t n) {
  auto b=static_cast<volatile unsigned char*>(p);
  while (n--) *b++=0;
}
struct Scratch {
  ProfileData profile{};
  char body[5201]{};
  ~Scratch() { wipe(this,sizeof(*this)); }
};
esp_err_t reply(httpd_req_t* r, const char* code, const char* body) {
  httpd_resp_set_status(r,code);
  httpd_resp_set_type(r,"application/json");
  httpd_resp_set_hdr(r,"Cache-Control","no-store");
  httpd_resp_set_hdr(r,"X-Content-Type-Options","nosniff");
  return httpd_resp_sendstr(r,body);
}
bool same_origin(httpd_req_t* r) {
  char host[64]{}, origin[80]{}, expected[80]{};
  if (httpd_req_get_hdr_value_str(r,"Host",host,sizeof(host))!=ESP_OK ||
      httpd_req_get_hdr_value_str(r,"Origin",origin,sizeof(origin))!=ESP_OK) return false;
  std::snprintf(expected,sizeof(expected),"http://%s",host);
  if (std::strcmp(origin,expected)) return false;
  // Require a numeric LAN address to prevent DNS rebinding through a foreign name.
  char ip[64]{};
  std::strcpy(ip,host);
  if (auto colon=std::strchr(ip,':')) {
    *colon++=0;
    if (!*colon || std::strspn(colon,"0123456789")!=std::strlen(colon)) return false;
  }
  in_addr addr{};
  if (inet_aton(ip,&addr)!=1) return false;
  const auto a=ntohl(addr.s_addr);
  return (a>>24)==10 || (a>>16)==0xc0a8 || (a>>20)==0xac1 || (a>>24)==127;
}
esp_err_t open_store(nvs_open_mode_t mode,nvs_handle_t* h) {
#ifdef CONFIG_SB_MQTT_SEPARATE_NVS
  auto e=nvs_flash_init_partition("mqttnvs");
  if (e!=ESP_OK) return e;
  return nvs_open_from_partition("mqttnvs","sb_home",mode,h);
#else
  return nvs_open("sb_home",mode,h);
#endif
}
bool copy_field(const cJSON* obj,const char* key,char* out,size_t cap,const char* allowed) {
  const auto item=cJSON_GetObjectItemCaseSensitive(obj,key);
  if (!cJSON_IsString(item) || !item->valuestring) return false;
  const auto s=item->valuestring;
  const auto n=std::strlen(s);
  if (!n || n>=cap) return false;
  for (size_t i=0;i<n;i++)
    if (allowed ? !std::strchr(allowed,s[i]) : (s[i]<32 || s[i]>126)) return false;
  std::memset(out,0,cap);
  std::memcpy(out,s,n+1);
  return true;
}
bool valid_host(const char* s) {
  size_t label=0;
  for (size_t i=0;s[i];i++) {
    if (s[i]=='.') {
      if (!label || s[i-1]=='-') return false;
      label=0;
    } else {
      if ((!label && s[i]=='-') || ++label>63) return false;
    }
  }
  return label && s[std::strlen(s)-1]!='-';
}
bool valid_ca(const char* s) {
  if (std::strncmp(s,"-----BEGIN CERTIFICATE-----",27) ||
      !std::strstr(s,"-----END CERTIFICATE-----")) return false;
  mbedtls_x509_crt crt;
  mbedtls_x509_crt_init(&crt);
  const int result=mbedtls_x509_crt_parse(&crt,reinterpret_cast<const unsigned char*>(s),std::strlen(s)+1);
  mbedtls_x509_crt_free(&crt);
  return result==0;
}
}

esp_err_t settings_get(httpd_req_t* r) {
  nvs_handle_t h{};
  auto p=new(std::nothrow) Scratch;
  if (!p) return reply(r,"503 Service Unavailable",R"({"error":"memory"})");
  bool configured=false;
  if (open_store(NVS_READONLY,&h)==ESP_OK) {
    size_t n=sizeof(p->profile);
    configured=nvs_get_blob(h,"mqtt_v1",&p->profile,&n)==ESP_OK &&
               n==sizeof(p->profile) && p->profile.version==1;
    nvs_close(h);
  }
  if (!configured) {
    delete p;
    return reply(r,"200 OK",R"({"configured":false})");
  }
  auto obj=cJSON_CreateObject();
  const auto& v=p->profile;
  if (!obj || !std::memchr(v.host,0,sizeof(v.host)) ||
      !std::memchr(v.clock,0,sizeof(v.clock)) || !std::memchr(v.id,0,sizeof(v.id)) ||
      !std::memchr(v.user,0,sizeof(v.user))) {
    cJSON_Delete(obj); delete p;
    return reply(r,"500 Internal Server Error",R"({"error":"invalid_profile"})");
  }
  cJSON_AddBoolToObject(obj,"configured",true);
  cJSON_AddStringToObject(obj,"host",v.host);
  cJSON_AddNumberToObject(obj,"port",v.high*256+v.low);
  cJSON_AddStringToObject(obj,"clock",v.clock);
  cJSON_AddStringToObject(obj,"id",v.id);
  cJSON_AddStringToObject(obj,"user",v.user);
  auto body=cJSON_PrintUnformatted(obj);
  cJSON_Delete(obj);
  delete p;
  if (!body) return reply(r,"503 Service Unavailable",R"({"error":"memory"})");
  const auto result=reply(r,"200 OK",body);
  cJSON_free(body);
  return result;
}

esp_err_t settings_post(httpd_req_t* r) {
  char type[40]{};
  if (!same_origin(r) || httpd_req_get_hdr_value_str(r,"Content-Type",type,sizeof(type))!=ESP_OK ||
      std::strcmp(type,"application/json") || !r->content_len || r->content_len>5200)
    return reply(r,"403 Forbidden",R"({"error":"request_rejected"})");
  auto p=new(std::nothrow) Scratch;
  if (!p) return reply(r,"503 Service Unavailable",R"({"error":"memory"})");
  size_t received=0;
  while (received<r->content_len) {
    const int n=httpd_req_recv(r,p->body+received,r->content_len-received);
    if (n<=0) { delete p; return ESP_FAIL; }
    received+=n;
  }
  auto obj=cJSON_ParseWithLength(p->body,received+1);
  auto& v=p->profile;
  constexpr char dns[]="abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.-";
  constexpr char id[]="abcdefghijklmnopqrstuvwxyz0123456789_";
  const auto port=cJSON_GetObjectItemCaseSensitive(obj,"port");
  bool ok=cJSON_IsObject(obj) && cJSON_IsNumber(port) && port->valuedouble>=1 &&
          port->valuedouble<=65535 && port->valuedouble==port->valueint &&
          copy_field(obj,"host",v.host,sizeof(v.host),dns) && valid_host(v.host) &&
          copy_field(obj,"clock",v.clock,sizeof(v.clock),dns) && valid_host(v.clock) &&
          copy_field(obj,"id",v.id,sizeof(v.id),id) &&
          copy_field(obj,"user",v.user,sizeof(v.user),nullptr) &&
          copy_field(obj,"password",v.password,sizeof(v.password),nullptr);
  nvs_handle_t h{};
  bool opened=ok && open_store(NVS_READWRITE,&h)==ESP_OK;
  if (opened) {
    const auto ca=cJSON_GetObjectItemCaseSensitive(obj,"ca");
    if (cJSON_IsString(ca) && ca->valuestring && *ca->valuestring) {
      const auto n=std::strlen(ca->valuestring);
      ok=n<sizeof(v.ca);
      if (ok) std::memcpy(v.ca,ca->valuestring,n+1);
    } else {
      size_t n=sizeof(v);
      if (nvs_get_blob(h,"mqtt_v1",&v,&n)!=ESP_OK || n!=sizeof(v)) {
        n=sizeof(v.ca);
        if (nvs_get_blob(h,"mqtt_ca",&v.ca,&n)!=ESP_OK || n>sizeof(v.ca))
          std::memset(v.ca,0,sizeof(v.ca));
      }
      // The old record may have overwritten the submitted fields.
      ok=copy_field(obj,"host",v.host,sizeof(v.host),dns) &&
         copy_field(obj,"clock",v.clock,sizeof(v.clock),dns) &&
         copy_field(obj,"id",v.id,sizeof(v.id),id) &&
         copy_field(obj,"user",v.user,sizeof(v.user),nullptr) &&
         copy_field(obj,"password",v.password,sizeof(v.password),nullptr);
    }
    v.ca[sizeof(v.ca)-1]=0;
    ok=ok && valid_ca(v.ca);
    if (ok) {
      v.version=1; v.high=port->valueint>>8; v.low=port->valueint;
      ok=nvs_set_blob(h,"mqtt_v1",&v,sizeof(v))==ESP_OK && nvs_commit(h)==ESP_OK;
    }
    nvs_close(h);
  } else ok=false;
  auto pass=cJSON_GetObjectItemCaseSensitive(obj,"password");
  if (cJSON_IsString(pass) && pass->valuestring) wipe(pass->valuestring,std::strlen(pass->valuestring));
  cJSON_Delete(obj);
  delete p;
  if (!ok) return reply(r,"400 Bad Request",R"({"error":"invalid_or_storage_error"})");
  request_reload();
  return reply(r,"200 OK",R"({"saved":true})");
}
}  // namespace smartbenchpsu::home::direct
