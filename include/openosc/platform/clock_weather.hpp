#pragma once

#include <cstdint>

namespace openosc {
enum class WeatherCondition : uint8_t {
    Clear, PartlyCloudy, Cloudy, Fog, Rain, Snow, Thunder, ClearNight, PartlyCloudyNight, Unavailable
};

struct ClockWeather {
    static constexpr unsigned CityLength = 32;
    static constexpr int NoCityOffset = 1440;
    WeatherCondition condition = WeatherCondition::Unavailable;
    int16_t tenthsC = 0;
    uint32_t ageMinutes = 0;
    char city[CityLength + 1] = "Wroclaw";
    int16_t cityOffsetMinutes = NoCityOffset;
};
} // namespace openosc
