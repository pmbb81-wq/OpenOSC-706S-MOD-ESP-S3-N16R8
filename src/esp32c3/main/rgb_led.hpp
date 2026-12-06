#pragma once
#include "esp_http_server.h"

namespace openosc::companion::web {
esp_err_t rgbLedPage(httpd_req_t *req);
esp_err_t rgbLedState(httpd_req_t *req, bool write);
}
