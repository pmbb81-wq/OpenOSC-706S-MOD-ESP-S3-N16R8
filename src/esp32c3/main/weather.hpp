#pragma once
#include "openosc/companion/protocol.hpp"

namespace openosc::companion {
class Weather {
public:
    struct City {
        int32_t latitude = 5110790, longitude = 1703850;
        char name[WeatherCityNameBytes + 1] = "Wroclaw";
    };
    void load();
    bool save(const City &city);
    City city() const;
    uint8_t interval() const;
    bool saveInterval(uint8_t minutes);
    void poll(uint32_t now, bool online);
    void reply(Frame &frame, uint32_t now, uint32_t utc, bool extended);
private:
    static void fetch(void *context);
    uint32_t fetchedAt_ = 0, nextFetch_ = 0;
    int temperature_ = 1000;
    int32_t cityOffsetSeconds_ = 0;
    uint32_t generation_ = 0;
    City city_{};
    uint8_t code_ = 255, day_ = 0;
    bool running_ = false;
    uint8_t interval_ = 15;
};
}
