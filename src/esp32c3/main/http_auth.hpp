#pragma once
#include "esp_http_server.h"
#include "network_identity.hpp"

namespace openosc::companion {
// Optional HTTP Basic protection for the admin portal and the Recovery page.
// The password lives in the PortalPasswordKey entry of the settings namespace. An empty
// password keeps the pages open, exactly as earlier builds did. Losing the password is
// recoverable: hold GPIO7 low during an ESP32 reset to erase the settings (the same
// factory-reset path that forces Recovery), then the pages open without a prompt again.

// True when the request may pass: no password is set, or its Authorization header carries it.
// The username of Basic credentials is ignored.
bool portalAuthorized(httpd_req_t *req, const char *password);
// Asks the browser (and every later request from it) for credentials.
esp_err_t portalChallenge(httpd_req_t *req);
}
