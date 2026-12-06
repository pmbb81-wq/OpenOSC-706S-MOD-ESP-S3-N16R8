# OpenOSC 706S MOD · ESP32-S3 N16R8

Nieoficjalny fork [OpenOSC](https://github.com/bve/OpenOSC) (baza: wersja **0.23.0**, GPL-3.0) przeznaczony dla miernika **ZoYI ZT706S** z rozbudowanym modułem bezprzewodowym na **ESP32-S3 (N16R8: 16 MB flash + 8 MB PSRAM)**. Zachowuje cały oryginalny kod STM32, protokoły i licencję; dodaje port companiona na S3, polskojęzyczne strony WWW, integrację z panelem Fyfar oraz zestaw poprawek bezpieczeństwa i jakości.

Opis rodzimego firmware (oscyloskop, multimetr, generator, Bode, dekodery, SCPI) znajduje się w [wiki upstream](https://github.com/bve/OpenOSC/wiki) i w [README upstream](https://github.com/bve/OpenOSC#readme) — tutaj opisuję **wszystko, co dotyczy tej wersji**.

---

## Wydanie v1.1

* **Multimetr ZT‑706S** — osobne przełączniki kodu paskowego i kodu SMD rezystora w menu Wyświetlacz. Kod paskowy ma cztery pełne paski o wysokości 22 pikseli i kontrastowy obrys. Oznaczenie SMD jest szacowane na podstawie pomiaru.
 <img width="314" height="242" alt="obraz" src="https://github.com/user-attachments/assets/85f20658-e716-4a22-9eb8-08b86abe0bc5" />

<img width="319" height="242" alt="obraz" src="https://github.com/user-attachments/assets/11945856-6971-4075-bdcf-266371cd9513" />

* 
* **Oscyloskop** — poprawki przepełnienia stosu przy rysowaniu persystencji i śladów referencyjnych. Licznik częstotliwości w trybie Auto pokazuje do dwóch szarych cyfr pomocnych w obserwacji dryftu.
* **RGB LED na ESP32‑S3** — sterowanie pojedynczą diodą na GPIO48, wybór koloru i jasności oraz trzy animacje demo.
* **Alarm napięcia ZOYI** — podwójne czerwone błyski powyżej 100 V DC (wartość bezwzględna) lub od 220 V AC / AC VFC. Wymaga otwartej karty RGB LED i aktywnego SCPI WebSocket. Miganie wygasa po utracie odczytu. Zgaszona dioda nie potwierdza braku napięcia.

[Pliki wydania v1.1](https://github.com/pmbb81-wq/OpenOSC-706S-MOD-ESP-S3-N16R8/releases/tag/v1.1) obejmują obraz `.OSC` dla miernika z zainstalowanym OpenOSC Recovery, obraz `-PANEL.bin` do OTA modułu, pełny obraz `-PANEL-USB.bin` do pierwszej instalacji ESP32‑S3 i sumy SHA‑256. Numer wydania forka to **v1.1**, a urządzenia nadal raportują wersję firmware **0.23.0**.

## 1. Co to jest

Zestaw trzech współpracujących elementów:

| Element | Sprzęt | Rola |
|---|---|---|
| **Firmware miernika** (STM32H7) | ZoYI ZT706S | oscyloskop 2×100 MHz, multimetr, generator, Bode, dekodery, FFT + dodatki tej wersji (wygaszacz zegar/pogoda, motywy, V.F.C., wskaźnik ładowania) |
| **Recovery** (STM32H7) | ZoYI ZT706S | second-stage bootloader: aktualizacje z pendrive'a, instalator `.OSC`, kopie bloku fabrycznego |
| **Companion** (ESP32-S3) | moduł N16R8 w kieszeni miernika | Wi-Fi/BLE SCPI, serwer WWW (ustawienia, panele, motywy, diagnostyka), ser CMSIS-DAP (bezprzewodowy SWD), aktualizacje OTA |

Companion rozmawia z miernikiem **UART-em po pinach SWD** (ramki COBS + CRC-16, autouzgadnianie prędkości do 4 Mbaud) i udostępnia sieć: TCP 5025 (SCPI), WebSocket 5026 (SCPI), HTTP 80 (panele), TCP 4441 (OpenOCD/CMSIS-DAP, tylko podczas aktywnej sesji SWD).

## 2. Zdjęcia — jak to wygląda

### Strony WWW modułu (serwowane z ESP32-S3)

| Portal ustawień | Usługi (w tym hasło portalu) |
|---|---|
| ![Ustawienia](.github/images-web/esp32-settings.jpg) | ![Usługi](.github/images-web/esp32-services.jpg) |

| Panel multimetru (Fyfar, PL) | Galeria motywów ekranu |
|---|---|
| ![Panel](.github/images-web/fyfar-panel.jpg) | ![Motywy](.github/images-web/themes-gallery.jpg) |

| Diagnostyka płyt — sidebar | Mapa ATX 24-pin (pozycje na wtyczce) |
|---|---|
| ![Motherboard](.github/images-web/motherboard-sidebar.jpg) | ![ATX](.github/images-web/atx-map.jpg) |

| Test zasilacza poza płytą | Battery SoC | Hasło dostępu |
|---|---|---|
| ![PSU](.github/images-web/psu-test.jpg) | ![SOC](.github/images-web/battery-soc.jpg) | ![Auth](.github/images-web/esp32-portal-access.jpg) |

### Ekran miernika (zrzesty interfejsu OpenOSC — jak upstream)

Oscyloskop z dwoma kanałami i pamięcią przebiegów oraz multimetr z analizą Bodego działają na tej wersji identycznie jak upstream:

![Oscyloskop](.github/images/scope.png) ![Multimetr](.github/images/multimeter-charge.png)

## 3. Nowe w tej wersji — firmware miernika (STM32)

* **Wygaszacz z zegarem i pogodą** — *Settings → Device → Power → Clock saver* (30/60/120 s). Czas w strefie **CET-CEST** (Polska, z poprawną zmianą czasu), czcionka/rozmiar/kolor konfigurowane. Pogodę pobiera moduł ESP32 (Open-Meteo, HTTPS) i przekazuje ramką towarzyszącą — działa też bez otwartej przeglądarki. Pierwsze naciśnięcie klawisza wybudza ekran pomiarowy.
* **Motywy ekranu ZOYI** — odczytywanym plikiem `/openosc/UI/theme.json` steruje się z galerii na module; na mierniku pozostaje motyw wbudowany jako awaryjny.
* **W.F.C. dla DC** — `SYST:DMM:VFC?` / `DMM:CONF:VOLT:VFC`, funkcja rozpoznawana jako 14 w `SYST:DMM:RES?`.
* **Wskaźnik ładowania ZT706S** — w trybie Volts/Percent obok `CHG` pokazywany jest realny pomiar napięcia baterii.
* Zmiany w UI widoczne na żywo przez **Live LCD** (podgląd bufora LCD miernika w przeglądarce, próbkowanie 100 ms).

## 4. Nowe w tej wersji — companion ESP32-S3 (port i funkcje)

**Port C3 → S3:**
* środowiska PlatformIO `esp32s3-n16r8`, `esp32s3-n16r8-panel`, `esp32s3-recovery` (C3 pozostaje domyślne);
* flash 16 MiB (DIO, 80 MHz), CPU 240 MHz, **PSRAM Octal 8 MiB** (recovery bez PSRAM);
* SWDIO przeniesione GPIO3 → **GPIO17** (GPIO3 to pin strapping S3); SWCLK GPIO4, RECOVERY GPIO5, NRST GPIO6;
* wybudzanie deep sleep przez **RTC EXT1** na GPIO4 (po wznowieniu przywrócenie trybu cyfrowego);
* weryfikacja **chip ID** przy OTA (C3=5 / S3=9) — także w skrypcie pakującym (app, recovery, bootloader, zgodność tablic partycji);
* log rozmiaru i wolnej PSRAM przy starcie;
* partycje (`partitions_s3.csv`): nvs 20 KiB, otadata 8 KiB, factory (Recovery web) 2 MiB @0x10000, companion 4 MiB @0x210000, **0x610000–0xFFFFFF bez partycji** (zarezerwowane, np. na przyszły rejestrator DMM);
* build release **`-Os`** (poprzednio dziedziczone `-Og` z domyślnej konfiguracji IDF).

**Funkcje sieciowe i bezpieczeństwa (nowe w tym fork):**
* **Hasło portalu (HTTP Basic)** — *Services → Portal access*. Po ustawieniu bramkuje **wszystkie strony** i **Recovery web**. Puste = otwarte jak dawniej. Odzyskiwanie: GPIO7 zmasowane do masy podczas resetu kasuje NVS (ustawienia, w tym hasło) i wymusza Recovery.
* **Blokada degradacji OTA** — nowszy porównywany jest `esp_app_desc.version` z zainstalowanym; starszy obraz odrzucany, aż do zaznaczenia „Allow an older version” (`?force=1`). Dotyczy probe i właściwego uploadu w Recovery.
* poprawki błędów: błędy odczytu HTTP zwracają **400** zamiast urwanego połączenia; `join()` zapisuje Wi-Fi do NVS **przed** konfiguracją radia; wszystkie kopiowania buforów sklejone do realnych rozmiarów pól IDF; `Weather::load()` pod spinlockiem; wzmocnione granice ramki statusu.
* CSRF: POST wymaga zgodnego `Origin`; usługi natywne (TCP/WS) bez zmian — patrz §8.

**Strony WWW (S3; opisane szczegółowo w §5):** portal ustawień (Wi-Fi, Pogoda, Usługi, Pliki, Aktualizacja, Motywy, Live LCD, Battery SoC, Motherboard, OpenOSC Panel).

**Panel multimetru = OpenOSC Panel (Fyfar).** Wariant `--panel` osadza gotowy, **spolszczony** bundle 0.31.0 pod `/panel/` (MIT, rewizja `272fb58`, łata `scripts/fyfar-panel-pl.patch`, przetłumaczony widok główny i multimetr). Stary adres `/dmm` (wbudowany panel tej wersji) przekierowuje 302 do `/panel/`; build bez flagi `--panel` zachowuje wbudowany `/dmm`. Panel łączy się przez WebSocket 5026 te same usługi SCPI — wymaga włączonego *Wi-Fi SCPI* i trybu DMM na mierniku; jedno połączenie bezprzewodowe naraz.

## 5. Strony modułu — co i jak działa

* **Ustawienia (80)** — tryby Wi-Fi (Station/Access point/Off, sieć `OpenOSC-XXXXXX`, hasło AP zmienialne), SNTP, moc TX, usługi (SCPI TCP/WS, BLE, uśpienie po bezczynności), zegar, limity.
* **Pogoda** — miasto (geokodowanie Open-Meteo) i interwał (1–60 min); wynik trafia do wygaszacza miernika ramką `Command::Weather`.
* **Pliki** — menedżer flasha miernika przez tunelowane żądania UART (list/pobierz/wgraj/zmień nazwę/katalogi/usuń).
* **Aktualizacja ESP32** — dwuetapowa: probe 288 B → restart do Recovery (trzymanie tej samej sieci/adresu za pomocą klucz `web_ota_v1`) → upload całego `.bin` → weryfikacja `esp_ota_end` + projekt + chip ID + wersja (blokada downgrade) → restart do aplikacji. Osobno „Update Recovery”.
* **Motywy** — galeria 34 motywów (podglądy JPEG w rodata) + import/eksport ZIP (motywy własne, `theme.json` ≤ 10 KiB, walidacja po stronie miernika).
* **Live LCD** — klatki LCD miernika (BMP przez WS SCPI) do podglądu na żywo i do weryfikacji zmian UI bez patrzenia na urządzenie.
* **Battery SoC** — szacunek naładowania z napięcia spoczynkowego (profil baterii, tryb demo, „Połącz z ZOYI”).
* **PC-Laptop Motherboard** — układ z panelem bocznym (6 widoków, router `#hash`, responsywny):
  * *Biblioteka elementów* — 18 typów elementów: tryb miernika, kolejność kroków, schemat sond, interpretacja; **pomiar prowadzony** z odczytem na żywo, progami PASS/FAIL i zapisem kroków;
  * *Mapa ATX 24-pin* — **fizyczny rysunek złącza** (rzęd 13–24 u góry z zatrzaskiem, 1–12 na dole), kolory kropki = kolory przewodów ATX; klik pinu mówi **gdzie leży na wtyczce** („rząd dolny, kolumna 3 od lewej”), filtry linii podświetlają np. wszystkie COM; tabela z nominalami i tolerancjami ATX; transfer pinu do karty pomiarów;
  * *Test zasilacza* — procedura poza płytą (+5 VSB przed mostkiem, PS_ON→COM przez rezystor, PW_OK);
  * *Linie i punkty testowe*, *Karty katalogowe* (wyszukiwarka datasheetów), *Karta pomiarów* (dziennik localStorage + CSV + licznik).

## 6. Instalacja / aktualizacja

### 6.1 Miernik (ZT706S)

1. **Recovery** (raz): wyłącz miernik, przytrzymaj **F1** i włącz (ekran `USB: Disk Driver`), podłącz USB, skopiuj `firmware/ZT706S/OpenOSC-Recovery-ZT706S-v0.23.0.ZTK` do folderu `firmware`. Bootloader sam instaluje i restartuje do Recovery.
2. **Firmware** (za każdym razem): Recovery uruchomione przytrzymaniem **F2** przy starcie → USB pokaże napęd → skopiuj wybrany `.OSC` (obecnie rekomendowany: **`OpenOSC-Firmware-ZT706S-v0.23.0-DUAL-REFERENCE.OSC`**) do `/openosc/UPDATE/` → wysuń napęd → w Recovery: **UPDATE FIRMWARE** → wskaż plik → **F3** potwierdź → start aplikacji.
   Uwaga: `.OSC` wymaga Recovery tej samej generacji (format pakietu 2); starsze Recovery odrzuci plik komunikatem, nic nie ruszając.
3. Powrót do firmware fabrycznego: oficjalny `.ZTK` producenta przez tryb F1 — kasuje OpenOSC, zostawia kalibrację.

### 6.2 Moduł ESP32-S3

* **Pierwszy flash:** osobna płytka zasilana z USB (bez miernika!):
  `esptool --chip esp32s3 -b 460800 write_flash 0x0 firmware/ESP32-S3/OpenOSC-Companion-ESP32-S3-N16R8-PANEL-USB.bin`
* **Dalej: OTA** z portalu (`/` → Aktualizacja ESP32) — `…-PANEL.bin` (aplikacja) i `…-PANEL-Recovery.bin` ( Recovery). Ważne: nazwy z `-PANEL` oznaczają wariant z panelem Fyfar; obrazy bez przyrostka to wariant podstawowy.
* **Testy integracyjne:** po wlutowaniu modułu w miernik nie podłączaj USB do obu urządzeń naraz — użyj izolowanego źródła (np. baterie AA).

## 7. Katalog plików w `firmware/`

`SHA256SUMS.txt` zawiera sumy wszystkich plików. **Bieżące** (rekomendowane): `ZT706S/OpenOSC-Firmware-ZT706S-v0.23.0-DUAL-REFERENCE.OSC`, `ZT706S/OpenOSC-Recovery-ZT706S-v0.23.0.ZTK`, `ESP32-S3/*-PANEL*.bin`, `ESP32-S3/OpenOSC-Companion-ESP32-S3-N16R8.bin|…-USB.bin|…-Recovery.bin` (wariant podstawowy), `panel-bundle/openosc-panel-0.31.0-PL.html.gz` (gotowy bundle dla `--existing-panel`).
Katalogi `ZT706S/warianty-historyczne/` i `ESP32-S3/history/` przechowują kolejne etapy prac (WEATHER, THEMES, CHG, VFC, KELVIN, NIXIE, MATRIX, POLSKI, WIFI-COLD-START, LCD-BRIGHTNESS, LIVE-LCD, BACKLIGHT-TIMEOUT, CET-CEST, HIGH-VOLTAGE, BATTERY-*, MOTHERBOARD*, PL/PL-VFC/WEATHER, PSRAM-Diagnostic itd.) — każdy to pełny, działający obraz; opisy poszczególnych funkcji w §3–5.

## 8. Sieć: co jest otwarte, co nie

| Usługa | Port | Uwierzytelnianie | Uwagi |
|---|---|---|---|
| Strony WWW + Recovery | 80 | **opcjonalne hasło portalu** | domyślnie puste; Basic auth, cache w przeglądarce |
| SCPI TCP | 5025 | brak (protokół) | wyłączany w Usługach |
| SCPI WebSocket | 5026 | brak (przeglądarki nie wysyłają auth na WS) | sprawdzane pochodzenie; panel tego wymaga |
| SWD TCP (CMSIS-DAP) | 4441 | deweloperka RDP0 + ręczny start | nasłuch **tylko w czasie sesji**; ktokolwiek w zasięgu może wtedy flashować STM32 — nie zostawiaj sesji otwartej |
| BLE SCPI | — | LE Secure Connections + 6-cyfrowy passkey | losowany co start |

Obrazy ESP nie są podpisane kryptograficznie (Secure Boot wyłączony); blokada downgrade + chip ID + projekt + checksum IDF to aktualny poziom ochrony. Traktuj sieć, w której pracuje moduł, jako zaufaną albo ustaw hasło portalu i wyłącz 5025/5026.

## 9. Budowanie

Wymagane: Windows/Linux, Python 3, PlatformIO Core (`py -m pip install platformio`). **Ścieżka projektu musi być ASCII i bez spacji** (CMake/Ninja/esptool gubią znaki specjalne na Windows).

```powershell
# wszystko (STM32 + companion C3 + releases z SHA256SUMS)
py scripts/build_firmware.py
# sam miernik (build/… i .pio/…)
pio run
# sam moduł S3 — wariant podstawowy
py scripts/build_firmware.py --esp32-only --esp-target esp32s3
# wariant z panelem Fyfar (używa gotowego bundle, bez Node.js)
py scripts/build_firmware.py --esp32-only --esp-target esp32s3 --panel --existing-panel
# wygoda: BUILD_S3_WINDOWS.cmd / BUILD_ESP32S3_PANEL_WINDOWS.cmd
```

* Panel od zera: `git clone https://github.com/Fyfar/openosc-panel private/openosc-panel` → `git -C private/openosc-panel checkout 272fb588db127c2870128fe118432a766cab0525` → `git -C private/openosc-panel apply ../../scripts/fyfar-panel-pl.patch` → `npm ci && npm run build:bundle` (potrzebny Node.js ≥ 20) → build bez `--existing-panel`.
* Motywy: `py -m pip install Pillow==13.0.0`, wrzuć `NN_name/theme.json + preview.png|jpg` do `tools/themes/OpenOSC-Theme-Pack/`, potem `py tools/themes/generate.py` (sprawdzenie: `--check`).
* Testy: `py -m unittest discover -s scripts/tests` (42 — pakowanie obrazów, partycje, font pack, i18n), `pio test -e native -e native_zt706s -e native_ui`, `py scripts/test_ui_screens.py` (UI + ASan/UBSan).
* CI: `build.yml` upstream (odpala się tylko w `bve/OpenOSC`) + **`build-s3.yml`** własny: buduje warianty S3, sprawdza `theme_pack`, testy pakowania, wypuszcza artefakt `OpenOSC-companion-esp32s3`.

## 10. Status testów i znane ograniczenia

* Potwierdzone: kompilacje wszystkich środowisk S3; OTA panelu na żywym module (probe→Recovery→upload→restart, 31 s); strony WWW z żywego urządzenia (zrzuty powyżej); testy Pythona 42/42; `theme_pack --check`; przekierowanie `/dmm`.
* Wymaga potwierdzenia na ławie: praca PSRAM w długich sesjach, wybudzanie EXT1 z realnego SWCLK, Wi-Fi/BLE przy zasilaniu z miernika, cały tor pomiarowy panelu Fyfar na żywym ZOYI, wymiana ramek przy 4 Mbaud.
* Znane: hasło portalu nie obejmuje WS/TCP (patrz tabela §8); aktualizacja OTA wymaga Recovery web w partycji factory; `version` obrazu = wersja pakietu (0.23.0).

## 11. Pochodzenie i licencja

* Kod bazowy: OpenOSC © upstream authors, **GPL-3.0-only** (plik `LICENSE`) — ten fork publikowany na tych samych warunkach; zmiany: naprawy, funkcje i opisy wymieniowe w §3–4, pliki `PORT_ESP32S3_PL.md` / `docs/DMM_SESSION_LOGGING.md` / workflow.
* Panel: [Fyfar/openosc-panel](https://github.com/Fyfar/openosc-panel) **MIT** (rewizja `272fb58` + łata PL); gotowy bundle w `firmware/panel-bundle/`.
* Komponenty: LVGL, ArduinoJson, zlib, FatFs, CMSIS-DSP, CMSIS/HAL ST, Noto/IBM Plex — licencje zgodnie z `vendor/` (GPL dopuszcza łączenie).
* Niniejszy projekt **nie jest** oficjalnym OpenOSC; producent miernika nie jest powiązany. Instalacja na własną odpowiedzialność.
