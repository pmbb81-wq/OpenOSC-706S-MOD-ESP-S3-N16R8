# OpenOSC 0.23.0 — port ESP32-S3 N16R8

Nieoficjalna modyfikacja przesłanego repozytorium. Zachowano oryginalną licencję, kod STM32, protokół i algorytmy pomiarowe.

## Windows 11 / PlatformIO

Zainstaluj Python 3 i PlatformIO Core w swoim środowisku (albo użyj terminala PlatformIO w VS Code). Otwórz terminal w katalogu zawierającym VERSION i scripts.

Trzymaj katalog projektu w ścieżce wyłącznie ASCII i bez spacji (na przykład
`C:\dev\openosc-s3`). ESP-IDF, CMake/Ninja i `esptool` bywają zawodne na ścieżkach
z polskimi znakami lub myślnikami specjalnymi, a konsole Windows dodatkowo je uszkadzają.

```powershell
py -m pip install platformio
py scripts/build_firmware.py --esp32-only --esp-target esp32s3
```

Możesz również uruchomić BUILD_S3_WINDOWS.cmd z tego katalogu. Po pomyślnym zbudowaniu oczekiwane pliki w build/esp32s3/:

- OpenOSC-Companion-ESP32-S3-N16R8-USB.bin — pełny obraz ESP, bootloader, partycje, Recovery i app.
- OpenOSC-Companion-ESP32-S3-N16R8.bin — tylko aplikacja ESP.
- OpenOSC-Companion-ESP32-S3-N16R8-Recovery.bin — tylko Recovery ESP.

Nie są to pliki STM32 (.OSC ani .ZTK). Nie używaj obrazów C3 na S3 ani obrazów S3 na C3. Wersja bazowa C3: `py scripts/build_firmware.py --esp32-only`.

## Panel multimetru na ESP32-S3

**Panel Fyfar (OpenOSC Panel) jest teraz głównym panelem multimetru.** W wariancie `--panel` obraz aplikacji S3 osadza gotowy, spolszczony pakiet pod adresem `/panel/`, a stary adres `/dmm` przekierowuje tam automatycznie. Link **OpenOSC Panel** w Ustawieniach ESP oraz w stronie *PC-Laptop Motherboard* otwiera panel.

Wymogi działania:
1. W Ustawieniach ESP → *Services* włącz **Wi-Fi SCPI (TCP 5025 / WebSocket 5026)** — panel łączy się z miernikiem przez `ws://<adres ESP>:5026/scpi` i korzysta z jednej usługi naraz.
2. Na ZT706S wybierz tryb **DMM**, otwórz `/panel/` i kliknij **Połącz**.
3. Panel obsługuje V.F.C. (`SYST:DMM:VFC?`, funkcja 14 w `SYST:DMM:RES?`) — wymaga firmware miernika z tej paczki (np. `OpenOSC-Firmware-ZT706S-v0.23.0-VFC.OSC` lub nowszy DUAL-REFERENCE).

Build: `py scripts\build_firmware.py --esp32-only --esp-target esp32s3 --panel --existing-panel` (albo `BUILD_ESP32S3_PANEL_WINDOWS.cmd`). Wyniki: `build\esp32s3\panel\OpenOSC-Companion-ESP32-S3-N16R8-PANEL*.bin` (przyrostek `-PANEL` odróżnia je od obrazów bazowych w `build\esp32s3\`). Odmiana podstawowa (bez panelu, z własną polską stroną `/dmm`) buduje się bez flagi `--panel`.

Oryginał: źródła Fyfar są publiczne — rewizja `272fb588db127c2870128fe118432a766cab0525` w `private/openosc-panel`. Gotowy bundle leży w `private/openosc-panel/dist/bundle/openosc-panel.html.gz` i zawiera już spolszczenie. Ponowne przetłumaczenie lub aktualizacja panelu wymaga Node.js (`npm ci`, `npm run build:bundle`) — teraz na tym komputerze brak node w PATH, więc używamy gotowego bundle z `--existing-panel`. [Źródła panelu i licencja MIT](https://github.com/Fyfar/openosc-panel/tree/272fb588db127c2870128fe118432a766cab0525)

W osobnym firmware ZT706S wyświetlanie baterii w trybie **Volts** lub **Percent** podczas ładowania pokazuje odczyt obok `CHG`. Wartość pochodzi z pomiaru baterii miernika. Gdy pomiar jest jeszcze niedostępny, pojawia się samo `CHG`.

Aktualizacja `OpenOSC-Firmware-ZT706S-v0.23.0-VFC.OSC` zawiera również zmianę wskaźnika ładowania. Panel sprawdza obsługę V.F.C. poleceniem `SYST:DMM:VFC?` i dopiero wtedy dodaje trzeci tryb napięcia. `DMM:CONF:VOLT:VFC` wybiera go bezpośrednio, a wynik `SYST:DMM:RES?` rozpoznaje go jako funkcję 14. Zakładka Generator wysyła `SYST:MODE GEN`, żeby przełączyć ekran miernika.

Wariant podstawowy S3 zawiera własny polskojęzyczny panel. W ustawieniach modułu włącz **Wi-Fi SCPI (TCP 5025 / WebSocket 5026)**. Wybierz na ZT706S tryb DMM, otwórz **Panel multimetru** na stronie modułu i kliknij **Połącz**. Panel korzysta z istniejącej usługi SCPI, która obsługuje jednego klienta bezprzewodowego naraz.

Panel pokazuje odczyt, funkcję, zakres, HOLD i REL, a także wykres, minimum, maksimum, średnią i rozstęp. Przechowuje w karcie przeglądarki do 10 000 odczytów i eksportuje je do CSV. Zapis długiej sesji bez otwartej przeglądarki zapewnia rejestrator w lokalnym firmware miernika, opisany w [DMM session logging](docs/DMM_SESSION_LOGGING.md).

## Wygaszacz z zegarem i pogodą

Wygląd i ustawienia wygaszacza pochodzą z lokalnego projektu Zoyi 703. Na ZT706S otwórz **Settings → Device → Power** i ustaw **Clock saver** na 30, 60 lub 120 sekund. W tym samym menu są **Clock time**, **Clock font**, **Clock size** i **Clock color**. Pierwsze naciśnięcie klawisza w czasie wygaszania przywraca ekran pomiarowy.

Zaktualizuj aplikację ESP32-S3 i firmware ZT706S. Do automatycznej pogody wybierz na module tryb **Station** z dostępem do internetu. Na stronie ustawień ESP otwórz **Pogoda** i wybierz miasto oraz interwał. Zegar główny pokazuje czas w Polsce, a zegar przy pogodzie czas wybranego miasta. Pogoda jest pobierana przez ESP32 bez otwartej przeglądarki. [Open-Meteo](https://open-meteo.com/en/docs)

## Instalacja firmware

Zbudowane lokalnie obrazy miernika znajdują się w `build/zt706s/`: `OpenOSC-Recovery-ZT706S-v0.23.0.ZTK` oraz `OpenOSC-Firmware-ZT706S-v0.23.0.OSC`. Recovery ma tę samą sumę SHA-256 co obraz ZT706S w oficjalnym wydaniu 0.22.21.

Pierwsze uruchomienie ESP32-S3 przeprowadź na osobnej płytce podłączonej przez USB, bez połączenia z miernikiem. Dla tej płytki pełny obraz to `OpenOSC-Companion-ESP32-S3-N16R8-USB.bin` (offset `0x0`). Pliki `.ZTK` i `.OSC` służą do instalacji na ZT706S przez [OpenOSC Recovery](https://github.com/bve/OpenOSC/wiki/OpenOSC-Recovery).

Opis modyfikacji upstream dotyczy ESP32-C3 SuperMini. Przed integracją S3 trzeba potwierdzić model i schemat konkretnej płytki oraz wydajność zasilania modułu w mierniku. Podczas testów po integracji odłącz USB od obu urządzeń i używaj wyłącznie izolowanego źródła niskiego napięcia, np. baterii AA. [Dokumentacja modułu upstream](https://github.com/bve/OpenOSC/wiki/Mod-ESP32-C3-Wireless-Module)

## Co zmieniono

- Dodano środowiska PlatformIO esp32s3-n16r8, esp32s3-recovery i opcjonalne esp32s3-n16r8-panel. Wersje C3 pozostały domyślne.
- Flash 16 MiB, DIO 80 MHz, CPU 240 MHz. PSRAM Octal 8 MiB (oczekiwany rozmiar N16R8), 80 MHz w aplikacji głównej; Recovery bez PSRAM.
- GPIO3 jest pinem strapping w S3; jego funkcję w kodzie przeniesiono na GPIO17. GPIO4 pozostaje wejściem wybudzania. Pozostałe wartości pinów zgodne z oryginalnym kodem (5, 6, 7). To mapowanie programowe, nie zweryfikowany schemat fizycznego modułu.
- Wybudzanie S3 przez RTC EXT1; po wznowieniu powrót GPIO4 do trybu cyfrowego. C3 zachowuje dotychczasowe GPIO wake.
- Częstotliwość CPU w opóźnieniach SWD wynika z konfiguracji ESP-IDF.
- Weryfikacja chip ID obrazu OTA wybierana dla docelowego układu. Skrypt pakujący dodatkowo sprawdza chip ID aplikacji, Recovery i bootloadera oraz zgodność tablic partycji.
- W logu aplikacji S3 pojawia się rozmiar PSRAM oraz wolna PSRAM.
- Nie dodano buzzer ani nowego systemu plików. Port zachowuje funkcje oryginalnego companion; nie jest to potwierdzenie ich działania na sprzęcie.
- Dodano opcjonalne hasło portalu (HTTP Basic, aplikacja i Recovery), blokadę starszej wersji przy aktualizacji OTA oraz budowanie zestawu S3 z `-Os` (patrz „Bezpieczeństwo modułu").
- Osobne stanowisko CI `.github/workflows/build-s3.yml` buduje obrazy S3, sprawdza zgodność `theme_pack.hpp` i uruchamia testy pakowania.

## Partycje S3

| Nazwa | Offset | Rozmiar |
|---|---|---|
| nvs | 0x9000 | 20 KiB |
| otadata | 0xE000 | 8 KiB |
| factory | 0x10000 | 2 MiB |
| companion | 0x210000 | 4 MiB |
| rezerwa (bez partycji) | 0x610000 | 9,9375 MiB |

Układ ma Recovery i jeden slot aplikacji. Obszar od `0x610000` do końca flasha nie ma
przydzielonej partycji — to zarezerwowane miejsce, na przykład na przyszły rejestrator DMM.
Aktualnie żaden kod tam nie zapisuje.

## Bezpieczeństwo modułu

- **Hasło portalu (opcjonalne).** W zakładce *Services → Portal access* można ustawić hasło.
  Od tej chwili strona administracyjna i strona Recovery żądają uwierzytelnienia HTTP Basic.
  Puste hasło pozostawia strony otwarte jak wcześniej. Utrata hasła: zmostkuj GPIO7 z masą
  i zresetuj moduł — factory reset kasuje ustawienia NVS, strony znowu są otwarte.
  Hasło portalu nie obejmuje gniazda WebSocket 5026 ani surowego SCPI TCP 5025 (protokół
  bez pola na kredytencje) — wyłączaj je, gdy moduł nie jest w zaufanej sieci.
- **Blokada starszej wersji przy OTA.** Aplikacja i Recovery odmawiają wgrania obrazu ESP
  starszego niż zainstalowany; pole „Allow an older version” w formularzu aktualizacji
  wymusza zgodę (`?force=1`). Obrazy nadal nie są kryptograficznie podpisane — weryfikacja
  to checksum IDF oraz zgodność projektu i układu.
- **Port SWD 4441** słucha wyłącznie w czasie aktywnej, ręcznie uruchomionej sesji
  Wireless SWD (tryb developerski + RDP0), nie w tle.
- Zestaw firmware S3 kompiluje się teraz z `-Os` (wcześniej dziedziczył `-Og` z domyślnej
  konfiguracji ESP-IDF).

## Testy i ograniczenia

`py -m unittest discover -s scripts/tests` zakończyło się wynikiem 42/42. Symulacja panelu objęła odpowiedzi SCPI w częściach, powtórzone odczyty, przeciążenie, zmianę funkcji, statystyki i CSV.

PlatformIO zbudowało aplikację i Recovery dla S3 oraz dla ZT706S. Pakowanie sprawdziło identyfikator układu, wersję aplikacji i zgodność tablic partycji S3. Działanie PSRAM, wybudzanie, Wi-Fi/BLE, wymiana ramek i aktualizacja OTA wymagają sprawdzenia na fizycznej płytce i mierniku.

Dokumentacja: https://docs.espressif.com/projects/esp-idf/en/v5.5/esp32s3/api-reference/system/sleep_modes.html

## Motywy ekranu ZOYI

Po aktualizacji **obu** firmware'ów otwórz zakładkę **Themes** w portalu ESP32-S3.
Galeria pod `/themes` działa lokalnie. Podglądy pochodzą z PNG w paczce
i są zapisane w obrazie jako pomniejszone JPEG. Wybór motywu zapisuje zweryfikowany
JSON w `/openosc/UI/theme.json` i od razu odświeża ekran ZOYI. Jeśli miernik jest
zajęty, zakończ otwarty zapis lub zamknij menu na mierniku i ponów próbę. Przycisk
powrotu do motywu wbudowanego odpowiada ID 0.

Aby dodać motyw, umieść `theme.json` i `preview.png` w nowym numerowanym folderze
pod `tools/themes/OpenOSC-Theme-Pack/`. Zachowaj numery istniejących folderów.
Uruchom `py -m pip install Pillow==13.0.0`, a następnie `py tools/themes/generate.py`.
Polecenie `py tools/themes/generate.py --check` weryfikuje wygenerowany nagłówek.

### Import i eksport ZIP

W zakładce Themes wybierz ZIP zawierający foldery z plikami theme.json
oraz opcjonalnymi preview.png lub preview.jpg. Import zastępuje poprzednią
paczkę w pamięci tej przeglądarki. Eksport zawiera motywy wbudowane i
zaimportowane. Kliknięcie Zastosuj przesyła JSON do walidacji na ZOYI.
Po zmianie skryptu galerii wygeneruj nagłówek poleceniem
py tools/themes/embed_archive.py.
