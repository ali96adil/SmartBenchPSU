#pragma once
#include "home.hpp"
#include "esp_http_server.h"

namespace smartbenchpsu::home::direct {
// Owned by the home task. Never run on the safety supervisor or MQTT callback.
const char* phase();
void request_reload();
// HTTP handlers never expose stored credentials.
esp_err_t settings_get(httpd_req_t* req);
esp_err_t settings_post(httpd_req_t* req);
void tick(bool station, Metrics metrics);
}  // namespace smartbenchpsu::home::direct
