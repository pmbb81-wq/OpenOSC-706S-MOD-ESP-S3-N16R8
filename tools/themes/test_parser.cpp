#include "openosc/settings/theme.hpp"
#include <cstdio>
#include <cstring>
#include "theme_pack.hpp"
int main() {
    unsigned passed = 0;
    for (const auto &item : openosc::companion::themePack::entries) {
        openosc::Theme result;
        if (!openosc::ThemeParser::parse(item.json, std::strlen(item.json), result)) {
            std::fprintf(stderr, "Rejected theme %u: %s\n", item.id, item.name);
            return 1;
        }
        ++passed;
    }
    openosc::Theme result;
    constexpr char invalid[] = "{\"schema\":1,\"colors\":{\"accent\":\"invalid\"}}";
    if (openosc::ThemeParser::parse(invalid, sizeof invalid - 1, result)) return 2;
    std::printf("%u embedded themes accepted and invalid color rejected\n", passed);
}
