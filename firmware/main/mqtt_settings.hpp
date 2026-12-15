#pragma once
#include "esp_http_server.h"

namespace smartbenchpsu::home::direct {
esp_err_t settings_get(httpd_req_t* req);
esp_err_t settings_post(httpd_req_t* req);
}
