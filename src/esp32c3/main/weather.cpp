#include "weather.hpp"
#include "esp_crt_bundle.h"
#include "esp_http_client.h"
#include "esp_timer.h"
#include "nvs.h"
#include "cJSON.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <cstdio>

namespace openosc::companion {
namespace {
portMUX_TYPE weatherLock = portMUX_INITIALIZER_UNLOCKED;
}

Weather::City Weather::city() const {
    portENTER_CRITICAL(&weatherLock);
    const auto selected = city_;
    portEXIT_CRITICAL(&weatherLock);
    return selected;
}

void Weather::load() {
    nvs_handle_t handle;
    if (nvs_open("weather", NVS_READONLY, &handle) != ESP_OK) return;
    City selected;
    size_t size = sizeof selected;
    const bool hasCity = nvs_get_blob(handle, "city", &selected, &size) == ESP_OK && size == sizeof selected;
    uint8_t minutes = 0;
    const bool hasInterval = nvs_get_u8(handle, "interval", &minutes) == ESP_OK && minutes >= 1 && minutes <= 60;
    nvs_close(handle);
    // Publish under the lock like every other writer: safe even if a fetch ever starts earlier.
    portENTER_CRITICAL(&weatherLock);
    if (hasCity) city_ = selected;
    if (hasInterval) interval_ = minutes;
    portEXIT_CRITICAL(&weatherLock);
}

uint8_t Weather::interval() const {
    portENTER_CRITICAL(&weatherLock);
    const auto minutes = interval_;
    portEXIT_CRITICAL(&weatherLock);
    return minutes;
}

bool Weather::saveInterval(uint8_t minutes) {
    nvs_handle_t handle;
    if (nvs_open("weather", NVS_READWRITE, &handle) != ESP_OK) return false;
    const bool saved = nvs_set_u8(handle, "interval", minutes) == ESP_OK && nvs_commit(handle) == ESP_OK;
    nvs_close(handle);
    if (!saved) return false;
    const uint32_t now = esp_timer_get_time() / 1000;
    portENTER_CRITICAL(&weatherLock);
    interval_ = minutes;
    nextFetch_ = now;
    portEXIT_CRITICAL(&weatherLock);
    return true;
}

bool Weather::save(const City &selected) {
    nvs_handle_t handle;
    if (nvs_open("weather", NVS_READWRITE, &handle) != ESP_OK) return false;
    const bool saved = nvs_set_blob(handle, "city", &selected, sizeof selected) == ESP_OK && nvs_commit(handle) == ESP_OK;
    nvs_close(handle);
    if (!saved) return false;
    const uint32_t now = esp_timer_get_time() / 1000;
    portENTER_CRITICAL(&weatherLock);
    city_ = selected;
    ++generation_;
    code_ = 255;
    nextFetch_ = now;
    portEXIT_CRITICAL(&weatherLock);
    return true;
}

void Weather::poll(uint32_t now, bool online) {
    if (!online) return;
    portENTER_CRITICAL(&weatherLock);
    const bool due = !running_ && int32_t(now - nextFetch_) >= 0;
    if (due) running_ = true;
    portEXIT_CRITICAL(&weatherLock);
    if (due && xTaskCreate(fetch, "weather", 12288, this, 1, nullptr) != pdPASS) {
        portENTER_CRITICAL(&weatherLock);
        running_ = false;
        nextFetch_ = now + 60000;
        portEXIT_CRITICAL(&weatherLock);
    }
}

void Weather::fetch(void *context) {
    auto &self = *static_cast<Weather *>(context);
    portENTER_CRITICAL(&weatherLock);
    const auto city = self.city_;
    const auto generation = self.generation_;
    portEXIT_CRITICAL(&weatherLock);
    uint8_t code = 255, day = 0;
    int temperature = 1000;
    int32_t offsetSeconds = 0;
    char url[220];
    std::snprintf(url, sizeof url, "https://api.open-meteo.com/v1/forecast?latitude=%.5f&longitude=%.5f"
                  "&current=temperature_2m,weather_code,is_day&timezone=auto",
                  city.latitude / 100000.0, city.longitude / 100000.0);
    esp_http_client_config_t config{};
    config.url = url;
    config.timeout_ms = 5000;
    config.crt_bundle_attach = esp_crt_bundle_attach;
    if (auto client = esp_http_client_init(&config)) {
        if (esp_http_client_open(client, 0) == ESP_OK) {
            char json[1536];
            const auto length = esp_http_client_fetch_headers(client);
            if (length >= 0 && length < int(sizeof json) && esp_http_client_get_status_code(client) == 200) {
                const int size = esp_http_client_read_response(client, json, sizeof json - 1);
                if (size > 0 && esp_http_client_is_complete_data_received(client)) {
                    json[size] = 0;
                    auto *root = cJSON_Parse(json);
                    const auto *current = cJSON_GetObjectItemCaseSensitive(root, "current");
                    const auto *temp = cJSON_GetObjectItemCaseSensitive(current, "temperature_2m");
                    const auto *weather = cJSON_GetObjectItemCaseSensitive(current, "weather_code");
                    const auto *sun = cJSON_GetObjectItemCaseSensitive(current, "is_day");
                    const auto *offset = cJSON_GetObjectItemCaseSensitive(root, "utc_offset_seconds");
                    if (cJSON_IsNumber(temp) && cJSON_IsNumber(weather) && cJSON_IsNumber(sun) &&
                        cJSON_IsNumber(offset) && offset->valueint >= -50400 && offset->valueint <= 50400 &&
                        weather->valueint >= 0 && weather->valueint <= 99 &&
                        temp->valuedouble >= -100 && temp->valuedouble <= 70) {
                        code = uint8_t(weather->valueint);
                        day = sun->valueint == 1;
                        temperature += int(std::lround(temp->valuedouble * 10));
                        offsetSeconds = offset->valueint;
                    }
                    cJSON_Delete(root);
                }
            }
        }
        esp_http_client_cleanup(client);
    }
    const uint32_t now = esp_timer_get_time() / 1000;
    portENTER_CRITICAL(&weatherLock);
    if (generation == self.generation_ && code != 255) {
        self.code_ = code;
        self.day_ = day;
        self.temperature_ = temperature;
        self.fetchedAt_ = now;
        self.cityOffsetSeconds_ = offsetSeconds;
    }
    if (generation == self.generation_)
        self.nextFetch_ = now + (code == 255 ? 60000u : uint32_t(self.interval_) * 60000u);
    self.running_ = false;
    portEXIT_CRITICAL(&weatherLock);
    vTaskDelete(nullptr);
}

void Weather::reply(Frame &frame, uint32_t now, uint32_t utc, bool extended) {
    uint32_t local = 0;
    if (utc) {
        static const bool zoneSet = [] {
            setenv("TZ", "CET-1CEST,M3.5.0/2,M10.5.0/3", 1);
            tzset();
            return true;
        }();
        (void)zoneSet;
        const time_t instant = utc;
        tm civil{};
        if (localtime_r(&instant, &civil)) local = 1 + civil.tm_hour * 3600 + civil.tm_min * 60 + civil.tm_sec;
    }
    put32(frame.data + 1, local);
    portENTER_CRITICAL(&weatherLock);
    const bool legacyCity = city_.latitude == 5110790 && city_.longitude == 1703850;
    frame.data[5] = extended || legacyCity ? code_ : 255;
    frame.data[6] = day_;
    put32(frame.data + 7, temperature_);
    const int32_t elapsed = int32_t(now - fetchedAt_);
    put32(frame.data + 11, code_ == 255 || elapsed < 0 ? 0 : uint32_t(elapsed) / 1000);
    frame.size = WeatherReplyBytes;
    if (extended) {
        const uint32_t citySeconds = utc && code_ != 255
            ? uint32_t((int64_t(utc) + cityOffsetSeconds_) % 86400) + 1 : 0;
        put32(frame.data + WeatherReplyBytes, citySeconds);
        const auto length = std::strlen(city_.name);
        std::memcpy(frame.data + WeatherCityReplyHeader, city_.name, length);
        frame.size = WeatherCityReplyHeader + length;
    }
    portEXIT_CRITICAL(&weatherLock);
}
}
