#include "openosc/ui/application_view.hpp"
#include "openosc/ui/components/scope_styles.hpp"
#include "openosc/acquisition/trigger_level.hpp"
#include <cstdio>
#include <cstring>
#include "openosc/ui/scope/format.hpp"
#include "openosc/ui/scope/tag_digits.hpp"
#include "openosc/ui/components/status_bar_layout.hpp"
#include "openosc/ui/components/status_icons.hpp"
#include <algorithm>

namespace openosc {
namespace {
constexpr const char *WeatherNames[] = {
    "Słonecznie", "Lekkie zachmurzenie", "Pochmurnie", "Mgła", "Opady deszczu", "Opady śniegu", "Burze", "Bezchmurna noc", "Lekkie zachmurzenie w nocy"
};
static_assert(sizeof WeatherNames / sizeof *WeatherNames == unsigned(WeatherCondition::Unavailable));

void drawWeatherIcon(lv_event_t *event) {
    const auto condition = *static_cast<const WeatherCondition *>(lv_event_get_user_data(event));
    auto *object = static_cast<lv_obj_t *>(lv_event_get_target(event));
    auto *layer = lv_event_get_layer(event);
    lv_area_t bounds;
    lv_obj_get_coords(object, &bounds);
    const auto shape = [&](int x, int y, int w, int h, int radius, uint32_t color) {
        lv_draw_rect_dsc_t fill;
        lv_draw_rect_dsc_init(&fill);
        fill.bg_color = lv_color_hex(color);
        fill.bg_opa = LV_OPA_COVER;
        fill.radius = radius;
        const lv_area_t area = {bounds.x1+x, bounds.y1+y, bounds.x1+x+w-1, bounds.y1+y+h-1};
        lv_draw_rect(layer, &fill, &area);
    };
    if (condition == WeatherCondition::Unavailable) return;
    const bool partly = condition == WeatherCondition::PartlyCloudy || condition == WeatherCondition::PartlyCloudyNight;
    if (condition == WeatherCondition::Clear || condition == WeatherCondition::PartlyCloudy) {
        const int x = condition == WeatherCondition::Clear ? 28 : 37;
        const int y = condition == WeatherCondition::Clear ? 26 : 20;
        constexpr uint32_t Sun = 0xffd45c;
        shape(x-12, y-12, 24, 24, 12, Sun);
        for (int dx : {-18, 0, 18})
            for (int dy : {-18, 0, 18})
                if (dx || dy) shape(x+dx-2, y+dy-2, 5, 5, 3, Sun);
        if (condition == WeatherCondition::Clear) return;
    }
    if (condition == WeatherCondition::ClearNight || condition == WeatherCondition::PartlyCloudyNight) {
        const int x = partly ? 39 : 28;
        const int y = partly ? 19 : 26;
        shape(x-16, y-16, 32, 32, 16, 0xd4dcff);
        shape(x-5, y-21, 29, 29, 15, 0x000000);
        if (!partly) {
            shape(44, 10, 5, 5, 2, 0xd4dcff);
            shape(46, 24, 4, 4, 2, 0xd4dcff);
            return;
        }
    }
    const int y = partly ? 13 : 4;
    constexpr uint32_t Cloud = 0xc9daeb;
    shape(4, y+16, 46, 16, 8, Cloud);
    shape(9, y+10, 19, 19, 10, Cloud);
    shape(19, y+3, 24, 26, 13, Cloud);
    if (condition == WeatherCondition::Fog) {
        shape(9, 39, 37, 3, 1, 0x8195ac);
        shape(14, 46, 27, 3, 1, 0x8195ac);
    } else if (condition == WeatherCondition::Rain || condition == WeatherCondition::Snow) {
        const bool rain = condition == WeatherCondition::Rain;
        for (int x : {13, 26, 39}) shape(x, 40, 5, rain ? 10 : 5, 3, rain ? 0x54bbff : 0xeef9ff);
    } else if (condition == WeatherCondition::Thunder) {
        shape(25, 31, 6, 10, 0, 0xffd45c);
        shape(24, 39, 14, 5, 0, 0xffd45c);
        shape(30, 43, 6, 8, 0, 0xffd45c);
    }
}
} // namespace

unsigned ApplicationView::matrixRandom(unsigned limit) {
    matrixSeed_ ^= matrixSeed_ << 13;
    matrixSeed_ ^= matrixSeed_ >> 17;
    matrixSeed_ ^= matrixSeed_ << 5;
    return matrixSeed_ % limit;
}

void ApplicationView::drawMatrix(lv_event_t *event) {
    const auto &self = *static_cast<const ApplicationView *>(lv_event_get_user_data(event));
    const auto *object = lv_event_get_target_obj(event);
    auto *layer = lv_event_get_layer(event);
    lv_area_t area;
    lv_obj_get_coords(object, &area);
    static constexpr char alphabet[] = "ABCDEFGHIJKLMNPQRSTUVWXYZ0123456789<>+-=*";
    static constexpr uint32_t greens[] = {
        0x082312, 0x0b3820, 0x0c4e29, 0x106537, 0x117d40,
        0x159449, 0x19b454, 0x27db70, 0x4af490, 0xaaffba,
    };
    lv_draw_label_dsc_t glyph;
    lv_draw_label_dsc_init(&glyph);
    glyph.font = ui::Elements::font(12);
    for (int x = 0; x < MatrixColumns; ++x) {
        const auto &column = self.matrixColumns_[x];
        for (int tail = 0; tail < column.length; ++tail) {
            const int row = column.head - tail;
            if (row < 0 || row >= 16) continue;
            uint32_t symbol = column.glyphSeed + uint32_t(row) * 0x9e3779b9u;
            symbol ^= symbol >> 16;
            glyph.color = lv_color_hex(greens[9 - tail * 9 / (column.length - 1)]);
            const lv_point_t at{area.x1 + 6 + x * 13, area.y1 + row * 15};
            lv_draw_character(layer, &glyph, &at, alphabet[symbol % (sizeof alphabet - 1)]);
        }
    }
}

void ApplicationView::matrixSaver(bool visible, uint32_t now) {
    if (!visible) {
        if (matrixSaver_ && !lv_obj_is_hidden(matrixSaver_)) lv_obj_set_hidden(matrixSaver_, true);
        return;
    }
    const bool starting = !matrixSaver_ || lv_obj_is_hidden(matrixSaver_);
    if (!matrixSaver_) {
        matrixSaver_ = lv_obj_create(lv_screen_active());
        lv_obj_remove_style_all(matrixSaver_);
        lv_obj_set_scrollable(matrixSaver_, false);
        lv_obj_set_size(matrixSaver_, 320, 240);
        lv_obj_set_style_bg_color(matrixSaver_, lv_color_hex(0), 0);
        lv_obj_set_style_bg_opa(matrixSaver_, LV_OPA_COVER, 0);
        lv_obj_add_event_cb(matrixSaver_, drawMatrix, LV_EVENT_DRAW_MAIN, this);
    }
    if (starting) {
        matrixSeed_ = now | 1u;
        matrixFrameAt_ = now;
        for (auto &column : matrixColumns_) {
            column = {now, uint16_t(matrixRandom(65536)), int8_t(int(matrixRandom(24)) - 10),
                      uint8_t(5 + matrixRandom(8)), uint8_t(65 + matrixRandom(95))};
        }
        lv_obj_move_foreground(matrixSaver_);
        lv_obj_set_hidden(matrixSaver_, false);
        return;
    }
    if (now - matrixFrameAt_ < 50) return;
    matrixFrameAt_ = now;
    bool changed = false;
    for (auto &column : matrixColumns_) {
        if (now - column.stepAt < column.period) continue;
        column.stepAt = now;
        if (++column.head >= 16 + column.length) {
            column.head = -int(matrixRandom(12));
            column.glyphSeed = uint16_t(matrixRandom(65536));
            column.length = 5 + matrixRandom(8);
            column.period = 65 + matrixRandom(95);
        }
        changed = true;
    }
    if (changed) lv_obj_invalidate(matrixSaver_);
}

void ApplicationView::clockSaver(bool visible, int seconds, unsigned face, unsigned size, uint32_t color,
                                 ClockWeather weather, uint32_t weatherColor, unsigned weatherSpeed) {
    if (!visible) {
        if (clockSaver_) lv_obj_set_hidden(clockSaver_, true);
        return;
    }
    if (!clockSaver_) {
        clockSaver_ = lv_obj_create(lv_screen_active());
        lv_obj_remove_style_all(clockSaver_);
        lv_obj_set_scrollable(clockSaver_, false);
        lv_obj_set_size(clockSaver_, 320, 240);
        lv_obj_set_style_bg_color(clockSaver_, lv_color_hex(0x000000), 0);
        lv_obj_set_style_bg_opa(clockSaver_, LV_OPA_COVER, 0);
        clockText_ = label(clockSaver_, "", 0, 0);
        lv_obj_set_width(clockText_, 320);
        lv_obj_set_style_text_align(clockText_, LV_TEXT_ALIGN_CENTER, 0);
    }
    if (clockSaverColor_ != color) {
        clockSaverColor_ = color;
        lv_obj_set_style_text_color(clockText_, lv_color_hex(color), 0);
    }
    const bool hasWeather = weather.condition != WeatherCondition::Unavailable;
    const bool wasWeather = shownWeather_.condition != WeatherCondition::Unavailable;
    const bool resize = clockSaverFace_ != face || clockSaverSize_ != size;
    if (resize) {
        clockSaverFace_ = face;
        clockSaverSize_ = size;
        const auto fonts = ui::MeterStyles::reading(face, size);
        for (unsigned i = 0; i < fonts.count; ++i) {
            unsigned digitWidth = 0;
            clockSaverFont_ = *fonts.fonts[i];
            // The large digit faces omit the colon. Both fonts inherit the label's color.
            clockSaverFont_.fallback = ui::Elements::font(40);
            for (char digit = '0'; digit <= '9'; ++digit)
                digitWidth = std::max(digitWidth, unsigned(lv_font_get_glyph_width(&clockSaverFont_, digit, 0)));
            const unsigned colonWidth = lv_font_get_glyph_width(&clockSaverFont_, ':', 0);
            if (6 * digitWidth + 2 * colonWidth <= 304) break;
        }
        lv_obj_set_style_text_font(clockText_, &clockSaverFont_, 0);
    }
    if (resize || hasWeather != wasWeather)
        lv_obj_set_y(clockText_, (hasWeather ? 176 : 240) / 2 - clockSaverFont_.line_height / 2);
    const bool clockChanged = shownClockSeconds_ != seconds;
    if (clockChanged) {
        char text[12] = "--:--:--";
        if (seconds >= 0) std::snprintf(text, sizeof text, "%02d:%02d:%02d", seconds / 3600 % 24, seconds / 60 % 60, seconds % 60);
        ui::Elements::setText(clockText_, text);
        shownClockSeconds_ = seconds;
    }
    const bool createWeather = hasWeather && !weatherIcon_;
    if (createWeather) {
        weatherIcon_ = lv_obj_create(clockSaver_);
        lv_obj_remove_style_all(weatherIcon_);
        lv_obj_set_scrollable(weatherIcon_, false);
        lv_obj_set_pos(weatherIcon_, 36, 143);
        lv_obj_set_size(weatherIcon_, 60, 54);
        lv_obj_add_event_cb(weatherIcon_, drawWeatherIcon, LV_EVENT_DRAW_MAIN, &shownWeather_.condition);
        weatherCity_ = label(clockSaver_, "", 108, 132);
        lv_obj_set_width(weatherCity_, 200);
        lv_label_set_long_mode(weatherCity_, LV_LABEL_LONG_DOT);
        lv_obj_set_style_text_font(weatherCity_, ui::Elements::font(14), 0);
        lv_obj_set_style_text_color(weatherCity_, lv_color_hex(0xecf4ff), 0);
        weatherClock_ = label(clockSaver_, "", 239, 132);
        lv_obj_set_style_text_font(weatherClock_, ui::Elements::font(14), 0);
        lv_obj_set_style_text_color(weatherClock_, lv_color_hex(0xecf4ff), 0);
        weatherText_ = label(clockSaver_, "", 108, 151);
        weatherAge_ = label(clockSaver_, "", 108, 185);
        lv_obj_set_width(weatherAge_, 200);
        lv_label_set_long_mode(weatherAge_, LV_LABEL_LONG_SCROLL_CIRCULAR);
        lv_obj_set_style_text_font(weatherText_, ui::Elements::font(24), 0);
        lv_obj_set_style_text_font(weatherAge_, ui::Elements::font(14), 0);
        lv_obj_set_style_text_color(weatherText_, lv_color_hex(0xecf4ff), 0);
        lv_obj_set_style_text_color(weatherAge_, lv_color_hex(weatherColor), 0);
        lv_obj_set_style_anim_duration(weatherAge_, lv_anim_speed_clamped(weatherSpeed, 300, 10000), 0);
    }
    const auto previous = shownWeather_;
    shownWeather_ = weather;
    const bool cityClock = hasWeather && seconds >= 0 && weather.cityOffsetMinutes != ClockWeather::NoCityOffset;
    if (weatherClock_) lv_obj_set_hidden(weatherClock_, !cityClock);
    if (weatherIcon_ && hasWeather != wasWeather) {
        lv_obj_set_hidden(weatherIcon_, !hasWeather);
        lv_obj_set_hidden(weatherCity_, !hasWeather);
        lv_obj_set_hidden(weatherText_, !hasWeather);
        lv_obj_set_hidden(weatherAge_, !hasWeather);
    }
    if (hasWeather) {
        const bool changed = previous.condition != weather.condition;
        const int cityWidth = cityClock ? 124 : 200;
        if (lv_obj_get_style_width(weatherCity_, LV_PART_MAIN) != cityWidth) lv_obj_set_width(weatherCity_, cityWidth);
        if (cityClock && (clockChanged || !wasWeather || previous.cityOffsetMinutes != weather.cityOffsetMinutes)) {
            const int local = (seconds + weather.cityOffsetMinutes * 60) % 86400;
            char time[12];
            std::snprintf(time, sizeof time, "%02d:%02d:%02d", local / 3600, local / 60 % 60, local % 60);
            ui::Elements::setText(weatherClock_, time);
        }
        if (changed) lv_obj_invalidate(weatherIcon_);
        if (!wasWeather || std::strcmp(previous.city, weather.city))
            ui::Elements::setText(weatherCity_, weather.city);
        if (changed || previous.tenthsC != weather.tenthsC) {
            char text[40];
            const int magnitude = weather.tenthsC < 0 ? -weather.tenthsC : weather.tenthsC;
            std::snprintf(text, sizeof text, "%s%d.%d °C", weather.tenthsC < 0 ? "-" : "",
                          magnitude / 10, magnitude % 10);
            ui::Elements::setText(weatherText_, text);
        }
        if (changed || previous.ageMinutes != weather.ageMinutes) {
            char text[96];
            const char *name = WeatherNames[unsigned(weather.condition)];
            if (weather.ageMinutes < 60)
                std::snprintf(text, sizeof text, "Pogoda: %s   /   Odczyt: %lu min temu", name, (unsigned long)weather.ageMinutes);
            else
                std::snprintf(text, sizeof text, "Pogoda: %s   /   Odczyt: %lu godz. temu", name, (unsigned long)(weather.ageMinutes / 60));
            ui::Elements::setText(weatherAge_, text);
        }
    }
    if (lv_obj_is_hidden(clockSaver_)) lv_obj_move_foreground(clockSaver_);
    lv_obj_set_hidden(clockSaver_, false);
}

namespace {
// The notice: two lines of IBM Plex 12 over the cards, grown upward to the status bar for a longer one.
constexpr int ToastX = 8, ToastWidth = 304, ToastHeight = 40, ToastPadding = 4, ToastBottom = 218;
constexpr int ToastTallest = ToastBottom - ui::StatusBarLayout::Height;
}
void ApplicationView::build(const Theme &theme) {
    host_.clear(); battery_.clear();
    if (menu_) lv_obj_delete(menu_);
    previewMenuIndex_ = -1;
    menuContent_.reset(); menuRetained_=false; draftPreviewObject_=nullptr; menuUptime_=nullptr; sessionTrendLive_=false;
    if (toast_) lv_obj_delete(toast_);
    if (generatorIndicator_) lv_obj_delete(generatorIndicator_);
    if (usbIndicator_) lv_obj_delete(usbIndicator_);
    if (wifiIndicator_) lv_obj_delete(wifiIndicator_);
    if (fps_) lv_obj_delete(fps_);
    if (trigger_) lv_obj_delete(trigger_);
    if (edge_) lv_obj_delete(edge_);
    if (channelTag_) lv_obj_delete(channelTag_);
    channelTag_ = nullptr;
    if (clock_) lv_obj_delete(clock_);
    if (clockSaver_) lv_obj_delete(clockSaver_);
    if (matrixSaver_) lv_obj_delete(matrixSaver_);
    matrixSaver_ = nullptr;
    clockSaver_ = clockText_ = weatherIcon_ = weatherCity_ = weatherClock_ = weatherText_ = weatherAge_ = nullptr;
    shownWeather_ = {};
    clockSaverSize_ = 0;
    clockSaverColor_ = 0xffffffff;
    shownClockSeconds_ = -2;

    bode_.clear();
    bodeHeader_ = false;
    clock_ = nullptr; clockInk_ = 0; clockLayout_ = 0; // The icons and the overview below are created at their usual places.
    channelTagChannel_ = NoTriggerChannel;
    overview_.clear();
    powerHold_.theme(theme);
    theme_ = &theme;
    notice_ = Notice::None;
    auto *screen = lv_screen_active();
    lv_obj_set_style_bg_color(screen, lv_color_hex(theme.background), 0);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
    lv_obj_set_style_text_color(screen, lv_color_hex(theme.foreground), 0);
    lv_obj_set_scrollable(screen, false);
    host_.build(screen, theme);
    applyScopeTheme(false); // The next measurement() activates with it.
    menu_ = lv_obj_create(screen);
    lv_obj_remove_style_all(menu_);
    lv_obj_set_size(menu_, 304, 218);
    lv_obj_set_style_bg_opa(menu_, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(menu_, lv_color_hex(theme.background), 0);
    lv_obj_set_style_border_color(menu_, lv_color_hex(theme.grid), 0);
    lv_obj_set_style_border_width(menu_, 1, 0);
    lv_obj_set_style_radius(menu_, 3, 0);
    lv_obj_set_scrollable(menu_, false);
    lv_obj_set_hidden(menu_, true);
    toast_ = label(screen, "", ToastX, ToastBottom - ToastHeight);
    lv_obj_set_size(toast_, ToastWidth, ToastHeight);
    ui::Elements::overlayPanel(toast_, shown());
    lv_obj_set_style_pad_all(toast_, ToastPadding, 0);
    lv_obj_set_hidden(toast_, true);
    using Layout = ui::StatusBarLayout;
    generatorIndicator_ = ui::StatusIcons::generator(screen, Layout::Generator.x, 4, theme.generator);
    lv_obj_set_hidden(generatorIndicator_, true);
    generatorOn_ = false;
    usbIndicator_ = ui::StatusIcons::usb(screen, Layout::Usb.x, 4, theme.accent);
    wifiIndicator_ = ui::StatusIcons::wifi(screen, Layout::Fps.right() - ui::StatusIcons::Width, 4, theme.accent);
    lv_obj_set_hidden(wifiIndicator_, true); wifiConnected_ = false;
    lv_obj_set_hidden(usbIndicator_,true); usbConnected_ = false;
    overview_.create(screen, theme);
    edge_ = lv_line_create(screen);
    lv_obj_set_pos(edge_,Layout::edge(Layout::Trigger).x,5);
    lv_obj_set_style_line_color(edge_,lv_color_hex(theme.muted),0);
    lv_obj_set_style_line_width(edge_,1,0);
    channelTag_ = lv_obj_create(screen);
    lv_obj_remove_style_all(channelTag_);
    lv_obj_set_size(channelTag_,plot::PlotFrame::TagWidth,plot::PlotFrame::TagHeight);
    lv_obj_set_pos(channelTag_,Layout::level(Layout::Trigger).x,5);
    lv_obj_add_event_cb(channelTag_,drawChannelTag,LV_EVENT_DRAW_MAIN,this);
    lv_obj_set_hidden(channelTag_,true);
    clock_ = lv_obj_create(screen); // Nothing of its own but the glyph: no background, no border.
    lv_obj_remove_style_all(clock_);
    lv_obj_set_size(clock_, Layout::ClockWidth, Layout::ClockHeight);
    lv_obj_set_pos(clock_, Layout::ClockBesideIcon.x, Layout::ClockYIcon); // Placed by placeClock().
    lv_obj_add_event_cb(clock_, drawClock, LV_EVENT_DRAW_MAIN, this);
    lv_obj_set_hidden(clock_, true);
    bode_.create(screen, theme); // Over the plot, under the toast (raised when shown).
    trigger_ = label(screen,"",Layout::level(Layout::Trigger).x+plot::PlotFrame::TagWidth+1,4);
    lv_obj_set_size(trigger_,Layout::LevelWidth-plot::PlotFrame::TagWidth-1,14);
    lv_obj_set_style_text_font(trigger_,ui::Elements::font(12),0);
    fps_ = label(screen,"",Layout::Fps.x,4);
    lv_obj_set_size(fps_,Layout::Fps.width,14);
    lv_obj_set_style_text_font(fps_,ui::Elements::font(12),0);
    lv_obj_set_style_text_align(fps_,LV_TEXT_ALIGN_RIGHT,0);
    lv_obj_set_style_text_color(fps_,lv_color_hex(theme.muted),0);
    lv_obj_set_hidden(fps_,true); fpsWanted_ = fpsVisible_ = false;
    battery_.create(screen);
    host_.statusX(Layout::StatusX);
    statusRight_ = -1;
}
void ApplicationView::capture(const scope::FrameView &frame, bool held, unsigned channel, DataStatus health) {
    scope_.update(frame, held, channel, health);
    if (!host_.overlayActive()) overview_.update(host_.waveform().model(), host_.channelView());
    refreshIndicators();
}
void ApplicationView::refreshIndicators() {
    // A state wider than its column hides what it would cover instead of overlapping it. The
    // right side (overview, USB, GEN) lies past the widest state and never gives way.
    using Layout = ui::StatusBarLayout;
    statusRight_ = host_.statusRight();
    const bool scope = mode_ == MeasurementMode::Oscilloscope && !bodeHeader_;
    overview_.visible(scope);
    const int wifiSpace = wifiConnected_ ? ui::StatusIcons::Width + Layout::Gap : 0;
    const bool trigger = scope && trigger_ && edge_ && Layout::trigger(statusRight_ + wifiSpace);
    if (wifiIndicator_) {
        const Layout::Column wifi{Layout::Fps.right() - ui::StatusIcons::Width, ui::StatusIcons::Width};
        const bool visible = wifiConnected_ && !bodeHeader_ && Layout::clear(statusRight_, wifi);
        lv_obj_set_hidden(wifiIndicator_, !visible);
        if (visible) raiseStatusIndicator(wifiIndicator_);
    }
    if (trigger_) lv_obj_set_hidden(trigger_, !trigger);
    if (edge_) lv_obj_set_hidden(edge_, !trigger);
    if (channelTag_) lv_obj_set_hidden(channelTag_, !trigger || channelTagChannel_ == NoTriggerChannel);
    placeFps();
    placeClock();
}
void ApplicationView::raiseStatusIndicator(lv_obj_t *indicator) {
    if (previewMenuIndex_ < 0) lv_obj_move_foreground(indicator);
}
// The run profile glyph: enabled in the Scope, left of the battery; beside a text battery USB, GEN and
// the overview close up. Moved only when the setting, the mode or the battery display changes (never
// by a reading, a state or the profile); the glyph unless no profile runs. No pill reaches either.
void ApplicationView::placeClock() {
    if (!clock_ || !usbIndicator_ || !generatorIndicator_ || !overview_.root()) return;
    using Layout = ui::StatusBarLayout;
    const bool on = clockEnabled_ && mode_ == MeasurementMode::Oscilloscope;
    const uint8_t layout = !on ? 0 : battery_.text() ? 2 : 1;
    if (layout != clockLayout_) {
        clockLayout_ = layout;
        const bool dense = layout == 2;
        lv_obj_set_x(usbIndicator_, (dense ? Layout::UsbDense : Layout::Usb).x);
        lv_obj_set_x(generatorIndicator_, (dense ? Layout::GeneratorDense : Layout::Generator).x);
        lv_obj_set_x(overview_.root(), (dense ? Layout::OverviewDense : Layout::Overview).x);
        lv_obj_set_pos(clock_, Layout::clock(dense).x, Layout::clockY(dense));
    }
    const bool visible = on && ui::ProfileGlyph::shown(clockMode_);
    if (visible == !lv_obj_is_hidden(clock_)) return;
    lv_obj_set_hidden(clock_, !visible);
    if (visible) raiseStatusIndicator(clock_);
}
// Its ink on the bar as shown (the Scope's look, light or dark); invalidated only when it changes.
void ApplicationView::paintClock() {
    if (!clock_) return;
    const auto &t = shown();
    const uint32_t ink = ui::ProfileGlyph::color(clockMode_, t.background, t.muted);
    if (ink == clockInk_) return;
    clockInk_ = ink;
    lv_obj_invalidate(clock_);
}
void ApplicationView::clockProfile(bool enabled, uint32_t mode) {
    if (!ui::ProfileGlyph::shown(mode)) mode = RunModeCount;
    if (enabled == clockEnabled_ && mode == clockMode_) return; // Each display pass: nothing to do.
    const bool letter = mode != clockMode_;
    clockEnabled_ = enabled; clockMode_ = mode;
    if (letter && clock_) lv_obj_invalidate(clock_);
    paintClock();
    placeClock();
}
void ApplicationView::drawClock(lv_event_t *event) {
    auto &self = *static_cast<ApplicationView *>(lv_event_get_user_data(event));
    auto *layer = lv_event_get_layer(event);
    lv_area_t area;
    lv_obj_get_coords(self.clock_, &area);
    lv_draw_rect_dsc_t ink;
    lv_draw_rect_dsc_init(&ink);
    ink.bg_color = lv_color_hex(self.clockInk_);
    using Glyph = ui::ProfileGlyph;
    for (int y = 0; y < Glyph::Height; ++y)
        for (int x = 0; x < Glyph::Width;) {
            if (!Glyph::ink(self.clockMode_, x, y)) { ++x; continue; }
            const int start = x;
            while (x < Glyph::Width && Glyph::ink(self.clockMode_, x, y)) ++x;
            lv_area_t run = {lv_coord_t(area.x1 + start), lv_coord_t(area.y1 + y), lv_coord_t(area.x1 + x - 1), lv_coord_t(area.y1 + y)};
            lv_draw_rect(layer, &ink, &run);
        }
}
// The counter has its own column; only a pill wide enough to reach it hides it.
void ApplicationView::placeFps(bool force) {
    using Layout = ui::StatusBarLayout;
    if (!fps_ || !trigger_) return; // Not built yet.
    const int shift = wifiConnected_ ? ui::StatusIcons::Width + Layout::Gap : 0;
    const Layout::Column counter{Layout::Fps.x - shift, Layout::Fps.width};
    // Keep the trigger in its original column: hide the counter if shifting would overlap it.
    const bool scope = mode_ == MeasurementMode::Oscilloscope;
    const bool visible = fpsWanted_ && Layout::clear(statusRight_, counter) && !bodeHeader_ &&
                         !(shift && scope && Layout::trigger(statusRight_ + shift));
    lv_obj_set_x(fps_, counter.x);
    if (!force && visible == fpsVisible_) return;
    fpsVisible_ = visible;
    lv_obj_set_hidden(fps_, !visible);
    if (visible) raiseStatusIndicator(fps_);
}
void ApplicationView::decoderResults(const ui::DecodeTable::Content &table, const char *info, const decoding::ResultSet *traced) {
    auto &t = host_.decodeTable();
    if (t.visible()) t.show(table, info);
    auto &strip = host_.decodeStrip();
    if (strip.visible()) strip.show(traced, table.sets, table.revision, host_.waveform().model().viewport());
}
void ApplicationView::batteryDisplay(uint32_t mode) {
    battery_.display(mode);
    refreshIndicators();
}
void ApplicationView::drawChannelTag(lv_event_t *event) {
    auto &self = *static_cast<ApplicationView *>(lv_event_get_user_data(event));
    auto *layer = lv_event_get_layer(event);
    lv_area_t area;
    lv_obj_get_coords(self.channelTag_, &area);
    lv_draw_rect_dsc_t box, ink;
    lv_draw_rect_dsc_init(&box); lv_draw_rect_dsc_init(&ink);
    box.bg_color = lv_color_hex(self.channelTagColor_);
    ink.bg_color = lv_color_hex(self.channelTagInk_);
    lv_draw_rect(layer, &box, &area);
    const int x0 = area.x1 + plot::TagDigits::Left, y0 = area.y1 + plot::TagDigits::Top;
    const unsigned digit = self.host_.channelView().slot(self.channelTagChannel_); // The source's on-screen number.
    for (int y = 0; y < plot::TagDigits::Height; ++y)
        for (int x = 0; x < plot::TagDigits::Width;) {
            if (!plot::TagDigits::ink(digit, x, y)) { ++x; continue; }
            const int start = x;
            while (x < plot::TagDigits::Width && plot::TagDigits::ink(digit, x, y)) ++x;
            lv_area_t run = {lv_coord_t(x0 + start), lv_coord_t(y0 + y), lv_coord_t(x0 + x - 1), lv_coord_t(y0 + y)};
            lv_draw_rect(layer, &ink, &run);
        }
}
void ApplicationView::refreshTriggerColors(unsigned channel) {
    if (!channelTag_ || channel >= NoTriggerChannel) return;
    const uint32_t color = scopeLook_.trigger(host_.channelView().slot(channel) ? scopeTheme_.channel2 : scopeTheme_.channel1);
    const uint32_t ink = scopeLook_.tagText(color);
    ui::Elements::textColor(trigger_, color);
    if (channel == channelTagChannel_ && color == channelTagColor_ && ink == channelTagInk_) return;
    const bool first = channelTagChannel_ == NoTriggerChannel;
    channelTagChannel_ = channel;
    channelTagColor_ = color;
    channelTagInk_ = ink;
    if (first) lv_obj_set_hidden(channelTag_, lv_obj_is_hidden(trigger_));
    lv_obj_invalidate(channelTag_);
}
void ApplicationView::scopeTrigger(const scope::TriggerSettings &trigger, const scope::ChannelMetadata &channel) {
    const auto threshold = trigger.comparatorLevel();
    char level[24];
    if (!channel.calibrated || !channel.probeDenominator ||
        !plot::Format::quantity(scope::TriggerLevel::shownVolts(threshold, channel), "V", level, sizeof level, 3))
        std::snprintf(level, sizeof level, "%d", threshold);
    if (!trigger_ || !edge_) return;
    scope_.triggerType(trigger.type);
    if (std::strcmp(lv_label_get_text(trigger_), level)) { lv_label_set_text(trigger_, level); placeFps(); }
    refreshTriggerColors(unsigned(trigger.channel));
    static const lv_point_precise_t rising[] = {{0, 9}, {3, 9}, {3, 1}, {7, 1}}, falling[] = {{0, 1}, {3, 1}, {3, 9}, {7, 9}};
    const auto *points = trigger.comparatorEdge() == scope::Edge::Rising ? rising : falling;
    if (lv_line_get_points(edge_) != points) lv_line_set_points(edge_, points, 4);
}
void ApplicationView::fps(bool visible, uint32_t value) {
    char text[20]; std::snprintf(text,sizeof text,"%lu fps",static_cast<unsigned long>(value));
    counter(visible, text);
}
void ApplicationView::counter(bool visible, const char *text) {
    fpsWanted_ = visible;
    const bool changed = fps_ && visible && std::strcmp(lv_label_get_text(fps_), text);
    if (changed) lv_label_set_text(fps_, text);
    placeFps(changed); // Its width changed: placed again.
}
void ApplicationView::scopeAppearance(const ScopeAppearance &appearance) {
    if (!appearance.valid() || appearance == scopeAppearance_) return;
    scopeAppearance_ = appearance;
    if (!theme_) return;
    applyScopeTheme(true);
    paintShell();
}
void ApplicationView::paintShell() {
    const auto &t = shown();
    auto *screen = lv_screen_active();
    lv_obj_set_style_bg_color(screen, lv_color_hex(t.background), 0);
    lv_obj_set_style_text_color(screen, lv_color_hex(t.foreground), 0);
    lv_obj_set_style_bg_color(menu_, lv_color_hex(t.background), 0);
    lv_obj_set_style_border_color(menu_, lv_color_hex(t.grid), 0);
    ui::Elements::overlayPanel(toast_, t);
    lv_obj_set_style_image_recolor(wifiIndicator_, lv_color_hex(t.accent), 0);
    lv_obj_set_style_image_recolor(usbIndicator_, lv_color_hex(t.accent), 0);
    lv_obj_set_style_image_recolor(generatorIndicator_, lv_color_hex(t.generator), 0);
    lv_obj_set_style_line_color(edge_, lv_color_hex(t.muted), 0);
    lv_obj_set_style_text_color(fps_, lv_color_hex(t.muted), 0);
    refreshTriggerColors(channelTagChannel_);
    overview_.palette(t);
    bode_.colors(t);
    paintClock();
}
// The Scope's theme: the base theme under the appearance's look (ScopeStyles); the host repaints the
// Scope with it when it shows, nothing is rebuilt.
void ApplicationView::applyScopeTheme(bool apply) {
    scopeLook_ = ui::ScopeStyles::look(*theme_, scopeAppearance_);
    ui::ScopeStyles::effective(*theme_, scopeLook_, scopeTheme_);
    host_.scopeTheme(&scopeTheme_, &scopeLook_, apply);
}
void ApplicationView::measurement(const ApplicationState &state) {
    if (unsigned(state.mode) >= InstrumentModeCount) return;
    mode_ = state.mode;
    menuUptime_ = nullptr;
    restoreMenuOrder();
    lv_obj_set_hidden(menu_, true);
    bode_.hide();
    bodeHeader_ = false;
    host_.activate(state.mode);
    paintShell(); // The Scope's appearance or the base theme, by the screen in front.
    ui::InstrumentScreen *screens[] = {&scope_, &meter_, &generator_};
    screens[unsigned(state.mode)]->activate(state);
    refreshIndicators();
}
void ApplicationView::bodePlot(const ui::BodeViewData &data) {
    host_.overlay(true);
    menuUptime_ = nullptr;
    restoreMenuOrder();
    lv_obj_set_hidden(menu_, true);
    if (!bodeHeader_) {
        bodeHeader_ = true;
        host_.status("BODE", ui::StatusTone::Neutral);
        refreshIndicators();
    }
    bode_.show(data);
    if (toastShowing()) lv_obj_move_foreground(toast_); // A notice stays over the plot.
}
void ApplicationView::generatorActive(bool enabled) {
    if (generatorOn_ == enabled) return;
    generatorOn_ = enabled;
    lv_obj_set_hidden(generatorIndicator_, !enabled);
    if (enabled) raiseStatusIndicator(generatorIndicator_);
}
void ApplicationView::wifiConnected(bool connected) {
    if (!wifiIndicator_ || wifiConnected_ == connected) return;
    wifiConnected_ = connected;
    refreshIndicators();
}
void ApplicationView::usbConnected(bool connected) {
    if (usbConnected_ == connected) return;
    usbConnected_ = connected; lv_obj_set_hidden(usbIndicator_,!connected);
    if (connected) raiseStatusIndicator(usbIndicator_);
}
void ApplicationView::notify(Tooltip kind, const char *text, uint32_t now, Notice notice) {
    if (!Tooltips::shown(tooltipsHidden_, kind)) return; // Before LVGL: a hidden kind costs nothing.
    const uint32_t current=lv_tick_get();
    if (int32_t(current-now)>0) now=current; // A file operation may have outlived the caller's tick.
    { // Two lines wrapped in IBM Plex 12, else in the condensed 11; a longer message grows the notice
        // upward to the status bar (12, then 11). A message is never cut; one taller still is reported.
        const int inset = ToastPadding + lv_obj_get_style_border_width(toast_, LV_PART_MAIN); // Each side of the text.
        const int Width = ToastWidth - 2 * inset;
        const auto candidates = ui::TextCandidates::of(text);
        auto policy = ui::TextPolicy::faces(font(12), font(11));
        policy.wrap = policy.critical = true;
        int box = ToastHeight - 2 * inset;
        auto choice = ui::TextFit::choose(candidates, policy, Width, box);
        if (!choice.fits()) choice = ui::TextFit::choose(candidates, policy, Width, box = ToastTallest - 2 * inset);
        ui::TextDiagnostics::report("Notice", candidates, policy, choice, Width, box);
        ui::TextFit::apply(toast_, choice);
        const int height = std::max(ToastHeight, std::min(ToastTallest, choice.height + 2 * inset));
        lv_obj_set_size(toast_, ToastWidth, height);
        lv_obj_set_pos(toast_, ToastX, ToastBottom - height);
    }
    lv_obj_set_hidden(toast_, false);
    lv_obj_move_foreground(toast_);
    toastUntil_ = now + 3000;
    notice_ = notice;
    noticeKind_ = kind;
}
void ApplicationView::channelView(const plot::ChannelView &view) {
    if (view == host_.channelView()) return;
    if (!menu_ || mode_ != MeasurementMode::Oscilloscope) {
        host_.channelView(view);
        return;
    }
    scope_.channelView(view);
    if (channelTag_) lv_obj_invalidate(channelTag_); // Its digit, even when both channels share a colour.
    refreshTriggerColors(channelTagChannel_);
    if (!host_.overlayActive()) overview_.update(host_.waveform().model(), view);
}
void ApplicationView::tooltips(uint8_t hidden) {
    tooltipsHidden_ = hidden;
    if (toastShowing() && !Tooltips::shown(hidden, noticeKind_)) dismissNotice(notice_);
}
void ApplicationView::dismissNotice(Notice kind) {
    if (!toastShowing() || notice_ != kind) return;
    lv_obj_set_hidden(toast_, true);
    notice_ = Notice::None;
}
void ApplicationView::service(uint32_t now) {
    host_.waveform().service(now);
    // The overview follows the projection itself, so HOLD pan and zoom move it without a new frame.
    if (mode_ == MeasurementMode::Oscilloscope && !host_.overlayActive()) overview_.update(host_.waveform().model(), host_.channelView());
    if (statusRight_ != host_.statusRight()) refreshIndicators(); // Also catches states set by the screens.
    // Panels that refresh themselves must not bury a message the user has yet to read.
    if (toastShowing() && lv_obj_get_index(toast_)+1!=int32_t(lv_obj_get_child_count(lv_obj_get_parent(toast_))))
        lv_obj_move_foreground(toast_);
    if (toastShowing() && int32_t(now - toastUntil_) >= 0) dismissNotice(notice_);
}
} // namespace openosc
