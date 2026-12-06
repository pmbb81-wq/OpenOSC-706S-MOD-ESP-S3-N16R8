#include "portal.hpp"
#include "http_auth.hpp"
#include "http_origin.hpp"
#include "http_fields.hpp"
#include "file_portal.hpp"
#include "network_identity.hpp"
#include "ota/boot.hpp"
#include "ota/upload.hpp"
#include "ota/web_network.hpp"
#include "portal_page.hpp"
#if CONFIG_IDF_TARGET_ESP32S3
#include "theme_gallery.hpp"
#include "live_lcd.hpp"
#include "battery_soc.hpp"
#include "motherboard.hpp"
#include "rgb_led.hpp"
#endif
#if CONFIG_IDF_TARGET_ESP32S3 && !OPENOSC_PANEL_BUNDLE
#include "dmm_page.hpp"
#endif
#include "freertos/task.h"
#include "lwip/sockets.h"
#include <cstring>
#include <iterator>
#include <memory>
#include <new>
#include <string_view>

namespace openosc::companion {
using web::field;
using web::number;

#if OPENOSC_PANEL_BUNDLE
namespace {
extern const char panelStart[] asm("_binary_openosc_panel_html_gz_start");
extern const char panelEnd[] asm("_binary_openosc_panel_html_gz_end");

esp_err_t panelPage(httpd_req_t *req, bool download) {
    httpd_resp_set_type(req, "text/html; charset=utf-8");
    httpd_resp_set_hdr(req, "Content-Encoding", "gzip");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    if (download) httpd_resp_set_hdr(req, "Content-Disposition", "attachment; filename=\"openosc-panel.html\"");
    return httpd_resp_send(req, panelStart, panelEnd - panelStart);
}
}
#endif

esp_err_t Portal::connect(httpd_handle_t server, int) {
    ++static_cast<Portal *>(httpd_get_global_user_ctx(server))->clients_;
    return ESP_OK;
}
void Portal::disconnect(httpd_handle_t server, int socket) {
    --static_cast<Portal *>(httpd_get_global_user_ctx(server))->clients_;
    close(socket);
}
esp_err_t Portal::request(httpd_req_t *req) { return static_cast<Portal *>(req->user_ctx)->serve(req); }
esp_err_t Portal::redirect(httpd_req_t *req, httpd_err_code_t) {
    wifi_mode_t mode;
    if (esp_wifi_get_mode(&mode) == ESP_OK && (mode == WIFI_MODE_AP || mode == WIFI_MODE_APSTA)) {
        httpd_resp_set_status(req, "302 Found");
        httpd_resp_set_hdr(req, "Location", "http://192.168.4.1/");
        return httpd_resp_send(req, nullptr, 0);
    }
    return httpd_resp_send_err(req, HTTPD_404_NOT_FOUND, "Page not found");
}
esp_err_t Portal::serve(httpd_req_t *req) {
    if (!portalAuthorized(req, network_.portalPassword())) return portalChallenge(req);
#if CONFIG_IDF_TARGET_ESP32S3
    if (req->method == HTTP_GET && web::themePath(req->uri, "/rgb-led")) return web::rgbLedPage(req);
    if (req->method == HTTP_GET && web::themePath(req->uri, "/rgb-led/state")) return web::rgbLedState(req, false);
    if (req->method == HTTP_GET && web::themePath(req->uri, "/motherboard")) {
        httpd_resp_set_type(req, "text/html; charset=utf-8");
        return httpd_resp_send(req, web::Motherboard, sizeof web::Motherboard - 1);
    }
    if (req->method == HTTP_GET && web::themePath(req->uri, "/battery-soc")) {
        httpd_resp_set_type(req, "text/html; charset=utf-8");
        httpd_resp_set_hdr(req, "Cache-Control", "no-store");
        return httpd_resp_send(req, web::BatterySoc, sizeof web::BatterySoc - 1);
    }
    if (req->method == HTTP_GET && web::themePath(req->uri, "/live-lcd")) {
        httpd_resp_set_type(req, "text/html; charset=utf-8");
        return httpd_resp_send(req, web::LiveLcd, sizeof web::LiveLcd - 1);
    }
    if (req->method == HTTP_GET && web::themeRoute(req->uri)) return web::serveThemes(req);
#endif
    if (req->method == HTTP_GET) {
        if (!std::strcmp(req->uri, "/lcd/brightness")) return lcdBrightness(req, files_);
#if OPENOSC_PANEL_BUNDLE
        // Older bookmarks and links keep working: the Fyfar panel replaced the built-in DMM page.
        if (!std::strcmp(req->uri, "/dmm")) {
            httpd_resp_set_status(req, "302 Found");
            httpd_resp_set_hdr(req, "Location", "/panel/");
            return httpd_resp_send(req, nullptr, 0);
        }
#endif
#if CONFIG_IDF_TARGET_ESP32S3 && !OPENOSC_PANEL_BUNDLE
        if (!std::strcmp(req->uri, "/dmm")) {
            httpd_resp_set_type(req, "text/html; charset=utf-8");
            httpd_resp_set_hdr(req, "Cache-Control", "no-store");
            return httpd_resp_send(req, web::DmmPage, sizeof web::DmmPage - 1);
        }
#endif
#if OPENOSC_PANEL_BUNDLE
        const std::string_view uri(req->uri);
        const auto path = uri.substr(0, uri.find('?'));
        if (path == "/panel/") return panelPage(req, false);
        if (path == "/panel/download") return panelPage(req, true);
        if (path == "/panel") {
            httpd_resp_set_status(req, "302 Found");
            httpd_resp_set_hdr(req, "Location", "/panel/");
            return httpd_resp_send(req, nullptr, 0);
        }
#endif
        if (!std::strcmp(req->uri, "/weather/interval")) {
            char minutes[4];
            std::snprintf(minutes, sizeof minutes, "%u", unsigned(weather_.interval()));
            httpd_resp_set_hdr(req, "Cache-Control", "no-store");
            return httpd_resp_sendstr(req, minutes);
        }
        if (!std::strcmp(req->uri, "/weather/city")) {
            const auto city = weather_.city();
            httpd_resp_set_type(req, "text/plain; charset=utf-8");
            httpd_resp_set_hdr(req, "Cache-Control", "no-store");
            return httpd_resp_sendstr(req, city.name);
        }
        return std::strcmp(req->uri, "/") ? ota::updateStatus(req, "application") :
            web::settings(req, network_.wifiPower(), network_.developmentAllowed(), network_.developmentEnabled(),
                          swdReady_.load(), swdFailed_.load());
    }
    if (!httpSameOrigin(req)) return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid origin");
#if CONFIG_IDF_TARGET_ESP32S3
    if (web::themePath(req->uri, "/rgb-led/state")) return web::rgbLedState(req, true);
    if (web::themePath(req->uri, "/themes/apply")) {
        if (req->content_len) {
            constexpr size_t MaxThemeBytes = 10240;
            if (req->content_len > MaxThemeBytes)
                return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Theme JSON exceeds 10 KiB");
            std::unique_ptr<char[]> json(new (std::nothrow) char[req->content_len + 1]);
            if (!json) return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Out of memory");
            size_t received = 0;
            while (received < req->content_len) {
                const int got = httpd_req_recv(req, json.get() + received, req->content_len - received);
                if (got <= 0) return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Could not read the theme body");
                received += got;
            }
            if (std::memchr(json.get(), 0, received))
                return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid theme JSON");
            json[received] = 0;
            return applyLcdTheme(req, files_, json.get());
        }
        uint32_t id;
        if (!web::themeId(req->uri, id))
            return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid theme ID");
        const auto *selected = web::findTheme(id);
        if (id && !selected) return httpd_resp_send_err(req, HTTPD_404_NOT_FOUND, "Unknown theme");
        return applyLcdTheme(req, files_, selected ? selected->json : nullptr);
    }
#endif
    if (!std::strcmp(req->uri, "/files")) return serveFiles(req, files_);
    if (!std::strcmp(req->uri, "/update")) return update(req, false);
    if (!std::strcmp(req->uri, "/update/recovery")) return update(req, true);
    if (!std::strcmp(req->uri, "/swd")) {
        if (req->content_len) return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Unexpected request body");
        if (!network_.developmentEnabled()) {
            httpd_resp_set_status(req, "403 Forbidden");
            return httpd_resp_sendstr(req, "Enable Development Mode before starting Wireless SWD.");
        }
        if (!swdReady_.load() || !network_.canSubmit()) {
            httpd_resp_set_status(req, "409 Conflict");
            return httpd_resp_sendstr(req, "GPIO link is busy. Use Wireless SWD on the instrument or retry when the link is idle.");
        }
        const auto sent = web::accepted(req, "Connecting to the target. Use the Wireless SWD port (TCP 4441).", "services");
        if (sent == ESP_OK) network_.submit({PortalRequest::Action::StartSwd});
        return sent;
    }
    const bool development = !std::strcmp(req->uri, "/development");
    if (development && !network_.developmentAllowed()) {
        httpd_resp_set_status(req, "403 Forbidden");
        return httpd_resp_sendstr(req, "Development Mode requires an active RDP0 instrument link.");
    }
    char form[384];
    if (!req->content_len || req->content_len >= sizeof form)
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid form size");
    size_t size = 0;
    while (size < req->content_len) {
        const int got = httpd_req_recv(req, form + size, req->content_len - size);
        if (got <= 0) return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Could not read the form");
        size += got;
    }
    form[size] = 0;
    if (!std::strcmp(req->uri, "/lcd/brightness")) {
        uint32_t value;
        if (!number(form, "percent", value, 100) || !files::brightnessChoice(value))
            return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid LCD brightness");
        const auto percent = uint8_t(value);
        return lcdBrightness(req, files_, &percent);
    }
    if (!std::strcmp(req->uri, "/weather/interval")) {
        uint32_t minutes;
        if (!number(form, "minutes", minutes, 60) || !minutes)
            return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid refresh interval");
        if (!weather_.saveInterval(uint8_t(minutes)))
            return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Interval could not be saved");
        return httpd_resp_sendstr(req, "OK");
    }
    if (!std::strcmp(req->uri, "/weather")) {
        Weather::City city;
        uint32_t latitude, longitude;
        if (!field(form, "city", city.name, sizeof city.name) || !*city.name ||
            std::strspn(city.name, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 .-") != std::strlen(city.name) ||
            !number(form, "lat", latitude, 18000000) || !number(form, "lon", longitude, 36000000))
            return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid weather city");
        city.latitude = int32_t(latitude) - 9000000;
        city.longitude = int32_t(longitude) - 18000000;
        if (!weather_.save(city)) return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "City could not be saved");
        return httpd_resp_sendstr(req, "OK");
    }
    PortalRequest command{};
    uint32_t a = 0, b = 0, c = 0;
    bool valid = false;
    if (!std::strcmp(req->uri, "/mode")) {
        command.action = PortalRequest::Action::Mode;
        valid = number(form, "mode", a, 2);
        command.mode = a;
    } else if (!std::strcmp(req->uri, "/join")) {
        command.action = PortalRequest::Action::Join;
        valid = field(form, "ssid", command.ssid, sizeof command.ssid) && *command.ssid &&
                field(form, "password", command.password, sizeof command.password) &&
                (!*command.password || std::strlen(command.password) >= 8);
    } else if (!std::strcmp(req->uri, "/services")) {
        command.action = PortalRequest::Action::Services;
        valid = number(form, "tcp", a, UINT8_MAX) && (a <= 1 || a == UINT8_MAX) &&
                number(form, "ble", b, UINT8_MAX) && (b <= 1 || b == UINT8_MAX) &&
                number(form, "idle", c, UINT8_MAX) && (c == UINT8_MAX || idleValid(c));
        command.tcp = a; command.ble = b; command.idle = c;
    } else if (!std::strcmp(req->uri, "/tx-power")) {
        command.action = PortalRequest::Action::WifiPower;
        valid = number(form, "power", a, UINT8_MAX) && wifiPowerValid(a);
        command.power = a;
    } else if (!std::strcmp(req->uri, "/ap-password")) {
        command.action = PortalRequest::Action::ApPassword;
        valid = field(form, "password", command.password, sizeof command.password) && validApPassword(command.password);
    } else if (!std::strcmp(req->uri, "/portal")) {
        command.action = PortalRequest::Action::PortalPassword;
        valid = field(form, "password", command.password, sizeof command.password); // An empty value clears it.
    } else if (development) {
        command.action = PortalRequest::Action::Development;
        valid = number(form, "mode", a, 1);
        command.mode = a;
    } else if (!std::strcmp(req->uri, "/time")) {
        command.action = PortalRequest::Action::Time;
        valid = number(form, "epoch", command.epoch, UINT32_MAX);
    }
    // HTTP handlers run serially and are the only producers. The main loop can only free queue space.
    if (!valid || !network_.canSubmit()) return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Settings could not be queued");
    using Action = PortalRequest::Action;
    const bool apPassword = command.action == Action::ApPassword;
    const bool portalPassword = command.action == Action::PortalPassword;
    const bool services = portalPassword || command.action == Action::Services || command.action == Action::Time || development;
    const char *message = apPassword ? "Reconnect with the new password when using the access point."
        : portalPassword ? "The pages will ask for this password. Keep it safe: losing it needs a factory reset of the module."
        : command.action == Action::Join || command.action == Action::Mode
            ? "Reconnect to the selected network if this page becomes unavailable."
            : "Return to settings to see the current values.";
    const auto sent = web::accepted(req, message, services ? "services" : "network");
    if (sent == ESP_OK) {
        // Deliver the response before changing the radio settings.
        if (apPassword || command.action == Action::Join || command.action == Action::Mode || command.action == Action::WifiPower)
            vTaskDelay(pdMS_TO_TICKS(300));
        network_.submit(command);
    }
    return sent;
}

esp_err_t Portal::update(httpd_req_t *req, bool recovery) {
    updating_.store(true);
    const struct ClearActivity {
        std::atomic<bool> &active;
        ~ClearActivity() { active.store(false); }
    } activity{updating_};
    if (recovery) {
        if (ota::uploadRecovery(req) != ESP_OK) return ESP_FAIL;
        return httpd_resp_sendstr(req, "Recovery verified and installed.");
    }
    if (!ota::applicationProbe(req))
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST,
            "Select the unmerged ESP32 companion application .bin. An older version needs Allow an older version.");
    if (!ota::webRecoveryAvailable())
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Update Recovery from this page before updating the companion.");
    ota::WebNetwork network;
    if (!ota::captureWebNetwork(network) || !ota::saveWebNetwork(network))
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Could not preserve the current network.");
    if (!ota::selectRecovery()) {
        ota::clearWebNetwork();
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Recovery image unavailable.");
    }
    httpd_resp_sendstr(req, "Restarting in update mode.");
    ota::restartOnNetwork();
}

void Portal::poll(bool up, bool swdReady) {
    swdReady_.store(up && swdReady);
    if (!up) { stop(); return; }
    if (server_) return;
    static constexpr const char *Paths[] = {
#if CONFIG_IDF_TARGET_ESP32S3
        "/themes", "/themes/preview", "/themes/json", "/themes/archive.js", "/themes/apply", "/live-lcd", "/battery-soc", "/motherboard", "/rgb-led", "/rgb-led/state",
#endif
        "/", "/mode", "/join", "/services", "/development", "/swd", "/time", "/tx-power", "/ap-password", "/portal", "/files", "/update", "/update/recovery", "/update/status", "/weather", "/weather/city", "/weather/interval",
#if CONFIG_IDF_TARGET_ESP32S3 || OPENOSC_PANEL_BUNDLE
        "/dmm",
#endif
#if OPENOSC_PANEL_BUNDLE
        "/panel", "/panel/", "/panel/download",
#endif
    };
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.max_uri_handlers = std::size(Paths) + 3; // GET and POST for brightness, plus POST for weather interval
#if CONFIG_IDF_TARGET_ESP32S3
    ++config.max_uri_handlers; // POST /rgb-led/state
#endif
    config.lru_purge_enable = true;
    config.recv_wait_timeout = 4;
    config.stack_size = 6144;
    config.keep_alive_enable = true;
    config.keep_alive_idle = 15;
    config.keep_alive_interval = 5;
    config.keep_alive_count = 3;
    config.global_user_ctx = this;
    config.global_user_ctx_free_fn = [](void *) {};
    config.open_fn = connect;
    config.close_fn = disconnect;
    if (httpd_start(&server_, &config) != ESP_OK) return;
    for (const char *path : Paths) {
        httpd_uri_t route{};
        const bool read = !std::strcmp(path, "/rgb-led") || !std::strcmp(path, "/rgb-led/state") || !std::strcmp(path, "/motherboard") || !std::strcmp(path, "/battery-soc") || !std::strcmp(path, "/live-lcd") || !std::strcmp(path, "/themes") || !std::strcmp(path, "/themes/preview") || !std::strcmp(path, "/themes/json") || !std::strcmp(path, "/themes/archive.js") || !std::strcmp(path, "/") || !std::strcmp(path, "/dmm") ||
            !std::strcmp(path, "/update/status") || !std::strcmp(path, "/weather/city") ||
            !std::strcmp(path, "/weather/interval") || !std::strncmp(path, "/panel", 6);
        route.uri = path; route.method = read ? HTTP_GET : HTTP_POST;
        route.handler = request; route.user_ctx = this;
        if (httpd_register_uri_handler(server_, &route) != ESP_OK) { stop(); return; }
    }
    for (auto method : {HTTP_GET, HTTP_POST}) {
        httpd_uri_t brightness{};
        brightness.uri = "/lcd/brightness";
        brightness.method = method;
        brightness.handler = request;
        brightness.user_ctx = this;
        if (httpd_register_uri_handler(server_, &brightness) != ESP_OK) { stop(); return; }
    }
    httpd_uri_t interval{};
    interval.uri = "/weather/interval"; interval.method = HTTP_POST;
    interval.handler = request; interval.user_ctx = this;
    if (httpd_register_uri_handler(server_, &interval) != ESP_OK) { stop(); return; }
#if CONFIG_IDF_TARGET_ESP32S3
    httpd_uri_t led{};
    led.uri = "/rgb-led/state"; led.method = HTTP_POST;
    led.handler = request; led.user_ctx = this;
    if (httpd_register_uri_handler(server_, &led) != ESP_OK) { stop(); return; }
#endif
    httpd_register_err_handler(server_, HTTPD_404_NOT_FOUND, redirect);
    files_.online(true);
}
void Portal::stop() {
    swdReady_.store(false);
    if (server_) {
        files_.online(false);
        httpd_stop(server_);
        server_ = nullptr;
    }
}
}
