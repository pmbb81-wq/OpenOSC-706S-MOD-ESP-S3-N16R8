#include "openosc/application/controller.hpp"
#include "openosc/companion/link.hpp"
#include <time.h>
#include "openosc/i18n/text.hpp"
#include "openosc/platform/board.hpp"
#include "openosc/platform/power.hpp"
#include "openosc/usb/instrument_usb.hpp"

namespace openosc {
#if defined(__arm__)
namespace {
int centralEuropeOffsetMinutes(uint32_t epoch) {
    const time_t instant = epoch;
    tm utc{};
    if (!gmtime_r(&instant, &utc)) return 60;
    // In March and October the transition is at 01:00 UTC on the last Sunday.
    const bool pastTransition = utc.tm_mday - utc.tm_wday >= 25 &&
                                (utc.tm_wday != 0 || utc.tm_hour >= 1);
    const bool summer = (utc.tm_mon > 2 && utc.tm_mon < 9) ||
                        (utc.tm_mon == 2 && pastTransition) || (utc.tm_mon == 9 && !pastTransition);
    return summer ? 120 : 60;
}
}
#endif
int ApplicationController::clockSeconds() const {
#if defined(__arm__)
    if (!manualClock_ && prefs_.clockZone != Preferences::CompanionZone) {
        const auto utc = companion::link().time(Board::milliseconds());
        if (!utc) return -1;
        const int offset = prefs_.clockZone == Preferences::CentralEuropeZone ? centralEuropeOffsetMinutes(utc) : 0;
        return int((uint64_t(utc) + offset * 60) % 86400);
    }
#endif
    if (clockStartSeconds_ < 0) return -1;
    const uint64_t elapsed = (data_.nowUs() - clockSetAtUs_) / 1000000;
    return int((uint64_t(clockStartSeconds_) + elapsed) % 86400);
}

void ApplicationController::closeClockSaver() {
    if (!clockSaverActive_) return;
    clockSaverActive_ = false;
    view_.clockSaver(false, -1);
    view_.matrixSaver(false, 0);
    applyBrightness();
}

// The one place the backlight follows the settings: the working brightness, or while idle the
// chosen idle level (never brighter than it). A confirmed power hold blanks it through shutdown.
void ApplicationController::applyBrightness() {
    if (!uiReady_) return;
    const unsigned level = clockSaverActive_
        ? (prefs_.idle.dimPercent ? prefs_.idle.dimmedBrightness(prefs_.brightness) : 10U)
        : dimmed_ ? prefs_.idle.dimmedBrightness(prefs_.brightness) : prefs_.brightness;
    PowerControl::brightness(shutdownBacklightOff_ ? 0 : level);
}
// The DMM's packet is usable while current, confirmed (no selection under way) and not held (the
// manual HOLD, the meter's own, a hold mode's capture); a thermocouple reads millivolts, never a range.
// Off or another instrument on show: nothing else is read, only the trigger serial is followed.
bool ApplicationController::measurementActivity() {
    MeasurementWake::Pass pass;
    pass.wake = prefs_.idle.wake;
    pass.mode = state_.mode;
    pass.triggers = data_.scopeTriggerEvents();
    const bool meterWakes = prefs_.idle.meterWakes() && state_.mode == MeasurementMode::Multimeter;
    const bool scopeWakes = prefs_.idle.scopeWakes() && state_.mode == MeasurementMode::Oscilloscope;
    if (meterWakes || scopeWakes)
        pass.instrument = shutdown_ == Shutdown::None && !autoBusy() && !bodeOwns() && !data_.zeroBusy();
    if (meterWakes && pass.instrument) {
        const auto &meter = data_.meter();
        pass.reading = &meter.latest();
        pass.usable = meter.status(data_.nowUs(), 2000000) == DataStatus::Ok && !meter.awaitingFunction() &&
                      data_.dmmSelectionStatus() != DataStatus::Busy && !meter.held() && !meter.holding() && !meter.thermocouple();
    }
    return measurementWake_.poll(pass);
}
bool ApplicationController::servicePower(uint32_t keys,uint32_t now,bool measured) {
    battery_.poll(now);
    if (uiReady_) { view_.batteryDisplay(prefs_.batteryDisplay); view_.battery(battery_.state()); }
    // The idle level the key was pressed under, before its activity restores the working brightness.
    const bool wake=keys && (clockSaverActive_ || prefs_.idle.wakeTakesKey(dimmed_,prefs_.brightness));
    if (keys) idle_.activity(now);
    if (shutdown_!=Shutdown::None) { closeClockSaver(); return wake; }
    if (measured) idle_.measured(now); // The backlight and the idle power-off restart; no key is taken.
    const auto low=lowBattery_.poll(battery_.state(),now);
    if (low.warning && uiReady_) view_.notify(Tooltip::Critical, tr(TextId::MsgLowBatteryPowerOffIn20Seconds),now);
    if (low.powerOff) {
        closeClockSaver();
        confirmAction_=ShutdownAction::PowerOff; requestShutdown(now); return wake;
    }
    // Work in progress keeps the instrument on: a configured USB host, Remote, GEN output, Serial DMM,
    // recordings, AUTO, calibrations, screenshots and image files. External power (PC9,
    // BatteryState::external) does not keep it on. PC9 is not proven VBUS: on a ZT703S it stayed HIGH on
    // battery after the cable was pulled (GitHub #23), and it then held the idle timer forever (#104).
    const bool usbConnected = usb_ && usb_->connected();
    const bool busy=remote_ || data_.generator().enabled() ||
        autoBusy() || data_.zeroBusy() || shots_.busy() || imageReader_.busy() || images_.clearing() || data_.scopeRecording() || data_.meterLogger().active() || data_.meterSession().active() ||
        (captures_ && captures_->clearing()) || data_.meterSerial().enabled();
    const auto state=idle_.poll(now,busy || usbConnected);
    const uint32_t saverDelay = uint32_t(prefs_.idle.clockSaverSeconds) * 1000;
    const bool saver = uiReady_ && saverDelay && idle_.inactiveMs(now) >= saverDelay &&
                       !busy && !bodeOwns() && !battery_.state().low && !idle_.powerOffWarning() &&
                       !recoveryPending_ && panel_ == Panel::None && !state_.settingsOpen;
    const bool saverChanged = saver != clockSaverActive_;
    clockSaverActive_ = saver;
    const bool matrix = saver && prefs_.saverStyle == Preferences::SaverStyle::Matrix;
    view_.matrixSaver(matrix, now);
    if (saverChanged || (saver && !matrix)) {
        auto weather = clockWeather_;
        if (weather.condition != WeatherCondition::Unavailable)
            weather.ageMinutes += uint32_t((data_.nowUs() - weatherUpdatedAtUs_) / 60000000);
#if defined(__arm__)
        if (!manualClock_ && prefs_.clockZone == Preferences::UtcZone && weather.cityOffsetMinutes != ClockWeather::NoCityOffset) {
            const auto utc = companion::link().time(now);
            if (utc) weather.cityOffsetMinutes = (weather.cityOffsetMinutes + centralEuropeOffsetMinutes(utc)) % 1440;
        }
#endif
        view_.clockSaver(saver && !matrix, clockSeconds(), prefs_.idle.clockFont, IdleSettings::ClockSizes[prefs_.idle.clockSize],
                         Preferences::ClockColors[prefs_.clockColor].rgb, weather,
                         Preferences::weatherTextColor(prefs_.weatherColor), Preferences::WeatherSpeeds[prefs_.weatherSpeed]);
    }
    // A USB session that needs the measurement screen must not reveal a dark idle backlight.
    const bool dimmed = state.dimmed && !(saverDelay && usbConnected);
    if (dimmed != dimmed_ || saverChanged) {
        dimmed_ = dimmed;
        applyBrightness();
    }
    if (state.warning && uiReady_) view_.notify(Tooltip::Critical, tr(TextId::MsgIdlePowerOffIn20Seconds),now);
    if (state.powerOff) { confirmAction_=ShutdownAction::PowerOff; requestShutdown(now); }
    return wake;
}
} // namespace openosc
