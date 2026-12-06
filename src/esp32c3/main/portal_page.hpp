#pragma once
#include "openosc/companion/wifi_power.hpp"
#include "esp_wifi.h"
#include "file_page.hpp"
#include "ota/web_page.hpp"
#include "web_layout.hpp"

namespace openosc::companion::web {
inline constexpr char SettingsStart[] = R"html(
<nav aria-label="Settings sections">
<a href="#network">Wi-Fi</a><a href="#weather">Pogoda</a><a href="#services">Services</a><a href="#files">Files</a><a href="#firmware">ESP32 Update</a>
)html"
#if CONFIG_IDF_TARGET_ESP32S3
R"html(<a href="/themes">Themes</a> <a href="/live-lcd">Live LCD</a> <a href="/battery-soc">Battery SoC</a> <a href="/motherboard">PC-Laptop Motherboard</a> <a href="/rgb-led">RGB LED</a>)html"
#endif
#if CONFIG_IDF_TARGET_ESP32S3 && !OPENOSC_PANEL_BUNDLE
R"html(<a href="/dmm" lang="pl">Panel multimetru</a>)html"
#endif
#if OPENOSC_PANEL_BUNDLE
R"html(<a href="/panel/">OpenOSC Panel</a>)html"
#endif
R"html(
</nav>
<main>
<section id="network" aria-labelledby="network-heading">
<h2 id="network-heading">Wi-Fi</h2>
<div class="panel">
<form class="row" method="post" action="/mode">
<h3>Mode</h3>
<div class="fields"><label>Connection mode <select name="mode">
)html";
inline constexpr char PowerStart[] = R"html(
</select></label></div>
<button>Apply mode</button>
</form>
<form class="row" method="post" action="/join">
<div><h3>Join a network</h3><p class="hint">Connects as a station.</p></div>
<div class="fields">
<label>Network name <input name="ssid" maxlength="32" autocomplete="off" autocapitalize="off" spellcheck="false" required></label>
<label>Wi-Fi password <input name="password" type="password" maxlength="63"></label>
</div>
<button>Connect</button>
</form>
<form class="row" method="post" action="/ap-password">
<div><h3>Access point</h3><p class="hint">Reconnect with the new password after saving.</p></div>
<div class="fields"><label>Access point password <input name="password" type="password" autocomplete="new-password" minlength="8" maxlength="63" required></label></div>
<button>Save password</button>
</form>
<form class="row" method="post" action="/tx-power">
<h3>Transmit power</h3>
<div class="fields"><label>Wi-Fi TX power limit <select name="power">
)html";
inline constexpr char SettingsRest[] = R"html(
</select></label></div>
<button>Apply TX power</button>
</form>
</div>
</section>
<section id="weather" aria-labelledby="weather-heading">
<h2 id="weather-heading">Pogoda</h2>
<div class="panel">
<form id="city-search" class="row">
<div><h3>Miasto na wygaszaczu</h3><p class="hint" id="city-current"></p></div>
<div class="fields"><label>Nazwa miasta <input id="city-query" minlength="2" maxlength="80" required></label></div>
<button>Szukaj</button>
</form>
<form id="city-save" class="row" hidden>
<div class="fields"><label>Wyniki <select id="city-results" required></select></label></div>
<button>Zapisz i odśwież</button>
</form>
<p id="city-status" class="hint" role="status"></p>
<form id="weather-interval" class="row">
<h3>Odświeżanie pogody</h3>
<div class="fields"><label>Interwał <select id="weather-minutes" disabled>
<option value="1">1 min</option><option value="3">3 min</option><option value="5">5 min</option>
<option value="10">10 min</option><option value="15">15 min</option><option value="60">60 min</option>
</select></label></div>
<button disabled>Zapisz interwał</button>
</form>
<p id="interval-status" class="hint" role="status"></p>
</div>
</section>
<section id="services" aria-labelledby="services-heading">
<h2 id="services-heading">Services</h2>
<form id="lcd-form" action="/lcd/brightness" method="post">
<label for="lcd-level">Jasność LCD</label>
<select id="lcd-level" name="percent" required>
<option value="" selected>Wybierz jasność</option>
<option value="10">10%</option><option value="20">20%</option><option value="30">30%</option><option value="40">40%</option><option value="50">50%</option><option value="60">60%</option><option value="70">70%</option><option value="80">80%</option><option value="90">90%</option><option value="100">100%</option>
</select>
<button type="submit">Ustaw</button>
<span id="lcd-status" role="status"></span>
</form>
<script>
(() => {
    const form = document.getElementById('lcd-form');
    const level = document.getElementById('lcd-level');
    const status = document.getElementById('lcd-status');
    const button = form.querySelector('button');
    const show = value => {
        level.value = Number(value) % 10 === 0 ? value : '';
        status.textContent = 'Ustawiona jasność: ' + value + '%';
    };
    level.disabled = button.disabled = true;
    fetch(form.action).then(response => {
        if (!response.ok) throw Error();
        return response.text();
    }).then(show).catch(() => {
        status.textContent = 'Nie udało się odczytać jasności miernika.';
    }).finally(() => { level.disabled = button.disabled = false; });
    form.addEventListener('submit', async event => {
        event.preventDefault();
        const body = new URLSearchParams(new FormData(form));
        level.disabled = button.disabled = true;
        status.textContent = 'Ustawianie…';
        try {
            const response = await fetch(form.action, {method: 'POST', body});
            if (!response.ok) throw Error();
            show(await response.text());
        } catch {
            status.textContent = 'Nie udało się zmienić jasności. Zamknij ustawienia na mierniku i spróbuj ponownie.';
        } finally {
            level.disabled = button.disabled = false;
        }
    });
})();
</script>
<div class="panel">
<form class="row" method="post" action="/services">
<div><h3>Remote control</h3><p class="hint">Keep current leaves a setting unchanged.</p></div>
<div class="fields">
<label>Wi-Fi SCPI (TCP 5025 / WebSocket 5026)
<select name="tcp"><option value="255">Keep current</option><option value="0">Off</option><option value="1">On</option></select>
</label>
<label>Bluetooth LE SCPI
<select name="ble"><option value="255">Keep current</option><option value="0">Off</option><option value="1">On</option></select>
</label>
<label>Sleep after inactivity
<select name="idle"><option value="255">Keep current</option><option value="0">Never</option><option value="1">1 min</option><option value="5">5 min</option><option value="15">15 min</option><option value="30">30 min</option></select>
</label>
</div>
<button>Apply services</button>
</form>
<form class="row" method="post" action="/time" onsubmit="this.epoch.value=Math.floor(Date.now()/1000)">
<div><h3>Time</h3><p class="hint">Set the module clock from this browser.</p></div>
<input type="hidden" name="epoch">
<button>Sync time</button>
</form>
<form class="row" method="post" action="/portal">
<div><h3>Portal access</h3><p class="hint">Pages and updates then ask for this password (HTTP Basic). An empty password leaves them open. Losing it needs GPIO7 held low during a module reset: the factory reset erases the settings.</p></div>
<div class="fields"><label>Access password <input name="password" type="password" autocomplete="new-password" minlength="8" maxlength="63"></label></div>
<button>Save access password</button>
</form>
)html";
inline constexpr char DevelopmentStart[] = R"html(
<form class="row" method="post" action="/development">
<div><h3>Development Mode</h3><p class="hint">Keep Wi-Fi available while the instrument is powered, including during STM32 restarts.</p></div>
<div class="fields"><label>Development Mode <select name="mode">
)html";
inline constexpr char DevelopmentEnd[] = R"html(
</select></label></div>
<button>Apply Development Mode</button>
</form>
)html";
inline constexpr char SwdStart[] = R"html(
<form class="row" method="post" action="/swd">
<div><h3>Wireless SWD</h3><p class="hint">Start the probe on TCP port 4441 when the instrument is in Recovery or the GPIO link is off. Use the instrument menu while the link is active.</p></div>
)html";
inline constexpr char SettingsEnd[] = R"html(
</div>
</section>
<section id="firmware" aria-labelledby="firmware-heading">
<h2 id="firmware-heading">ESP32 Update</h2>
<p class="hint update-target">Update the ESP32 Wireless Module here. To update the instrument, use OpenOSC Recovery on the instrument.</p>
)html";

inline esp_err_t option(httpd_req_t *req, unsigned value, bool selected, const char *label, const char *unit = "") {
    char text[84];
    const int size = std::snprintf(text, sizeof text, "<option value=\"%u\"%s>%s%s</option>",
                                  value, selected ? " selected" : "", label, unit);
    if (size < 0 || size >= int(sizeof text)) return ESP_FAIL;
    return httpd_resp_sendstr_chunk(req, text);
}

inline esp_err_t developmentMode(httpd_req_t *req, bool enabled) {
    if (httpd_resp_sendstr_chunk(req, DevelopmentStart) != ESP_OK ||
        option(req, 0, !enabled, "Off") != ESP_OK ||
        option(req, 1, enabled, "On") != ESP_OK) return ESP_FAIL;
    return httpd_resp_sendstr_chunk(req, DevelopmentEnd);
}

inline constexpr char WeatherScript[] = R"html(
<script>
(() => {
  const search = document.getElementById('city-search');
  const save = document.getElementById('city-save');
  const select = document.getElementById('city-results');
  const status = document.getElementById('city-status');
  const current = document.getElementById('city-current');
  let cities = [];
  let busy = false;
  const intervalForm = document.getElementById('weather-interval');
  const minutes = document.getElementById('weather-minutes');
  const intervalStatus = document.getElementById('interval-status');
  const intervalButton = intervalForm.querySelector('button');
  fetch('/weather/interval', {cache:'no-store'}).then(async response => {
    if (!response.ok) throw Error();
    const value = (await response.text()).trim();
    if (![...minutes.options].some(option => option.value === value))
      minutes.add(new Option(value + ' min', value));
    minutes.value = value;
    minutes.disabled = intervalButton.disabled = false;
  }).catch(() => { intervalStatus.textContent = 'Nie udało się odczytać interwału.'; });
  intervalForm.onsubmit = async event => {
    event.preventDefault();
    if (intervalButton.disabled) return;
    intervalButton.disabled = true;
    const value = minutes.value;
    try {
      const response = await fetch('/weather/interval', {
        method:'POST', body:new URLSearchParams({minutes:value})
      });
      if (!response.ok) throw Error();
      intervalStatus.textContent = 'Zapisano odświeżanie co ' + value + ' min.';
    } catch {
      intervalStatus.textContent = 'Nie udało się zapisać interwału.';
    } finally { intervalButton.disabled = false; }
  };
  async function currentCity() {
    const response = await fetch('/weather/city', {cache:'no-store'});
    if (!response.ok) throw Error('Nie można odczytać zapisanego miasta.');
    current.textContent = 'Zapisane miasto: ' + await response.text();
  }
  currentCity().catch(error => { status.textContent = error.message; });
  search.onsubmit = async event => {
    event.preventDefault();
    if (busy) return;
    const name = document.getElementById('city-query').value.trim();
    if (name.length < 2) return;
    busy = true;
    select.replaceChildren();
    save.hidden = true;
    status.textContent = 'Szukam w Open-Meteo…';
    try {
      const query = new URLSearchParams({name, count:'15', language:'en'});
      const response = await fetch('https://geocoding-api.open-meteo.com/v1/search?' + query,
                                   {signal:AbortSignal.timeout(10000)});
      if (!response.ok) throw Error();
      cities = (await response.json()).results || [];
      cities.forEach((city, index) => {
        const label = [...new Set([city.name, city.admin1, city.country].filter(Boolean))].join(', ');
        select.add(new Option(label, index));
      });
      save.hidden = !cities.length;
      status.textContent = cities.length ? 'Wybierz miejscowość.' : 'Brak wyników.';
    } catch {
      status.textContent = 'Wyszukiwanie wymaga dostępu przeglądarki do internetu.';
    } finally { busy = false; }
  };
  save.onsubmit = async event => {
    event.preventDefault();
    if (busy || !select.value) return;
    busy = true;
    const city = cities[Number(select.value)];
    const name = city.name.replace(/[łŁ]/g, char => char === 'ł' ? 'l' : 'L')
      .normalize('NFKD').replace(/[^A-Za-z0-9 .-]/g, '').trim().slice(0, 32).trim() ||
      (document.getElementById('city-query').value.replace(/[^A-Za-z0-9 .-]/g, '').trim().slice(0, 32).trim()) ||
      'City ' + city.id;
    const body = new URLSearchParams({city:name, lat:Math.round(city.latitude * 100000) + 9000000,
                                      lon:Math.round(city.longitude * 100000) + 18000000});
    try {
      const response = await fetch('/weather', {method:'POST', body});
      if (!response.ok) throw Error();
      await currentCity();
      status.textContent = 'Zapisano. ESP32 pobierze pogodę, a miernik odczyta nowe dane.';
    } catch {
      status.textContent = 'Nie udało się potwierdzić zapisu miasta.';
    } finally { busy = false; }
  };
})();
</script>
)html";

inline esp_err_t settings(httpd_req_t *req, uint8_t power, bool development, bool developmentEnabled, bool swdReady, bool swdFailed) {
    wifi_mode_t mode = WIFI_MODE_NULL;
    esp_wifi_get_mode(&mode);
    if (begin(req) != ESP_OK || httpd_resp_sendstr_chunk(req, SettingsStart) != ESP_OK ||
        option(req, 2, mode == WIFI_MODE_AP || mode == WIFI_MODE_APSTA, "Access point") != ESP_OK ||
        option(req, 1, mode == WIFI_MODE_STA, "Station") != ESP_OK ||
        option(req, 0, mode == WIFI_MODE_NULL, "Off") != ESP_OK ||
        httpd_resp_sendstr_chunk(req, PowerStart) != ESP_OK) return ESP_FAIL;
    for (const auto &level : WifiPowerLevels) {
        if (option(req, level.quarters, level.quarters == power, level.dbm, " dBm") != ESP_OK) return ESP_FAIL;
    }
    if (httpd_resp_sendstr_chunk(req, SettingsRest) != ESP_OK ||
        (development && developmentMode(req, developmentEnabled) != ESP_OK)) return ESP_FAIL;
    if (developmentEnabled &&
        (httpd_resp_sendstr_chunk(req, SwdStart) != ESP_OK ||
         (swdFailed && httpd_resp_sendstr_chunk(req, "<p class=\"hint\">Wireless SWD did not start. Check target power and RDP0.</p>") != ESP_OK) ||
         httpd_resp_sendstr_chunk(req, swdReady ? "<button>Start Wireless SWD</button></form>" :
                                  "<button disabled>Start Wireless SWD</button></form>") != ESP_OK)) return ESP_FAIL;
    if (httpd_resp_sendstr_chunk(req, SettingsEnd) != ESP_OK || ota::updateControls(req, true) != ESP_OK ||
        httpd_resp_sendstr_chunk(req, "</section>") != ESP_OK ||
        httpd_resp_sendstr_chunk(req, FilesPage) != ESP_OK ||
        httpd_resp_sendstr_chunk(req, "</main>") != ESP_OK ||
        httpd_resp_sendstr_chunk(req, FilesScript) != ESP_OK ||
        httpd_resp_sendstr_chunk(req, WeatherScript) != ESP_OK ||
        httpd_resp_sendstr_chunk(req, NavigationScript) != ESP_OK) return ESP_FAIL;
    return end(req);
}
}
