#include "http_auth.hpp"
#include "mbedtls/base64.h"
#include <cstring>

namespace openosc::companion {
namespace {
// Basic <base64 user:password>. The decoded pair never exceeds the form's limits.
constexpr size_t HeaderBytes = 256, CredentialsBytes = 160;

bool same(const char *saved, const char *supplied) {
    const size_t length = std::strlen(saved);
    if (std::strlen(supplied) != length) return false;
    unsigned difference = 0;
    for (size_t i = 0; i < length; ++i)
        difference |= unsigned(uint8_t(saved[i])) ^ unsigned(uint8_t(supplied[i]));
    return !difference;
}
}

bool portalAuthorized(httpd_req_t *req, const char *password) {
    if (!*password) return true;
    char header[HeaderBytes];
    if (httpd_req_get_hdr_value_str(req, "Authorization", header, sizeof header) != ESP_OK ||
        std::strncmp(header, "Basic ", 6) != 0) return false;
    unsigned char credentials[CredentialsBytes];
    size_t written = 0;
    const auto *encoded = reinterpret_cast<const unsigned char *>(header + 6);
    if (mbedtls_base64_decode(credentials, sizeof credentials - 1, &written, encoded, std::strlen(header + 6)) != 0)
        return false;
    credentials[written] = '\0';
    const auto *text = reinterpret_cast<const char *>(credentials);
    const auto *separator = std::strchr(text, ':');
    return same(password, separator ? separator + 1 : text);
}

esp_err_t portalChallenge(httpd_req_t *req) {
    httpd_resp_set_status(req, "401 Unauthorized");
    httpd_resp_set_hdr(req, "WWW-Authenticate", "Basic realm=\"OpenOSC module\", charset=\"UTF-8\"");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    return httpd_resp_sendstr(req, "The OpenOSC module asks for its access password.");
}
}
