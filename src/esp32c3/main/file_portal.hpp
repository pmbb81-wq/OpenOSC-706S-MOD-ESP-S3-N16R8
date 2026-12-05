#pragma once
#include "esp_http_server.h"
#include "file_mailbox.hpp"

namespace openosc::companion {
esp_err_t applyLcdTheme(httpd_req_t *req, FileMailbox &mailbox, const char *json);
esp_err_t lcdBrightness(httpd_req_t *req, FileMailbox &mailbox, const uint8_t *value = nullptr);
esp_err_t serveFiles(httpd_req_t *req, FileMailbox &mailbox);
}
