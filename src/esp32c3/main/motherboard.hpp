#pragma once
namespace openosc::companion::web {
inline constexpr char Motherboard[] = R"html(<!doctype html>
<html lang="pl"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>PC-Laptop Motherboard · OpenOSC</title>
<style>
:root{color-scheme:dark;font:16px/1.55 system-ui;--bg:#0a1018;--panel:#111e2c;--panel2:#0b1520;--line:#24384d;--line2:#3a5875;
--text:#eaf2ff;--muted:#9db1c9;--blue:#8ce4ff;--pass:#92f2bd;--fail:#ffabb3}
*{box-sizing:border-box}body{margin:0;background:radial-gradient(1100px 520px at 82% -120px,#17334c,transparent) fixed,var(--bg);color:var(--text)}
a{color:var(--blue)}h1{font-size:clamp(1.5rem,4vw,2.3rem);letter-spacing:-.03em;margin:2px 0 4px}h2,h3{margin:0 0 8px}h2{font-size:1.15rem}
p,label,dd{color:var(--muted)}p{margin:0 0 10px}
.shell{display:grid;grid-template-columns:270px minmax(0,1fr);gap:26px;width:min(1240px,100% - 28px);margin:auto;padding:20px 0 44px;align-items:start}
/* --- panel boczny --- */
aside{position:sticky;top:20px;background:rgba(15,26,38,.78);backdrop-filter:blur(10px);border:1px solid var(--line);border-radius:18px;padding:14px;display:grid;gap:12px}
.brand{display:flex;gap:10px;align-items:center;padding:2px 6px 0}
.brand i{width:34px;height:34px;border-radius:50%;background:conic-gradient(from 210deg,#8ce4ff,#4ade80,#ffd23f,#8ce4ff)}
.brand div{display:grid;line-height:1.15}<strong>OpenOSC</strong><small style="color:var(--muted)">Diagnostyka płyt</small>
.menu{display:grid;gap:4px}
.menu a{display:flex;align-items:center;gap:10px;min-height:46px;padding:8px 12px;border:1px solid transparent;border-radius:12px;
color:var(--muted);text-decoration:none;font-weight:600;font-size:.92rem}
.menu a svg{flex:0 0 auto;width:20px;height:20px;stroke:currentColor;fill:none;stroke-width:1.7;stroke-linecap:round;stroke-linejoin:round}
.menu a:hover{color:var(--text);background:#16283c}
.menu a[aria-current=page]{color:var(--text);background:#17334c;border-color:#3f6f96;box-shadow:inset 3px 0 0 var(--blue)}
.menu .count{margin-left:auto;font:700 .72rem ui-monospace,monospace;color:var(--bg);background:var(--blue);border-radius:999px;padding:1px 8px}
.side-links{display:grid;gap:4px;border-top:1px solid var(--line);padding-top:10px;font-size:.86rem}
/* --- treść --- */
main{min-width:0}
.safety{display:flex;gap:10px;align-items:flex-start;background:rgba(255,201,129,.09);border:1px solid #6b5636;border-radius:14px;padding:10px 14px;margin:0 0 14px;color:#f4d9ae;font-size:.9rem}
.safety svg{flex:0 0 auto;width:20px;height:20px;margin-top:2px;stroke:currentColor;fill:none;stroke-width:1.8}
.kicker{font:700 .76rem ui-monospace,monospace;letter-spacing:.08em;text-transform:uppercase;color:var(--blue)}
#view-desc{max-width:72ch}
.card{background:var(--panel);border:1px solid var(--line);border-radius:18px;padding:clamp(16px,3vw,26px);margin:0 0 16px;min-width:0}
.view.enter{animation:fade .2s ease}
@keyframes fade{from{opacity:0;transform:translateY(6px)}to{opacity:1}}
.grid2{display:grid;grid-template-columns:minmax(0,.85fr) minmax(0,1.15fr);gap:20px}
select,input,button{font:inherit;color:inherit;background:#0c1622;border:1px solid #45627d;border-radius:10px;padding:8px 11px;min-height:44px;max-width:100%}
input{width:100%}button{cursor:pointer}button:hover{border-color:var(--blue);background:#19364a}
:focus-visible{outline:2px solid var(--blue);outline-offset:3px}
dl{margin:12px 0}dt{font-weight:700;color:var(--blue)}dd{margin:0 0 10px}
.field{display:grid;gap:4px}.fields{display:grid;gap:8px;margin:12px 0}
table{width:100%;border-collapse:collapse;overflow-wrap:anywhere}th,td{text-align:left;padding:8px;border-bottom:1px solid var(--line)}
button.remove{min-height:36px;font-size:.8rem}footer{margin:22px 0;color:var(--muted);font-size:.86rem}
.fixture{margin:12px 0;padding:14px;border:1px solid var(--line);border-radius:14px;background:var(--panel2)}
.probe-map{display:grid;grid-template-columns:1fr minmax(72px,auto) 1fr;align-items:center;text-align:center;gap:6px;margin:12px 0}
.tip{padding:6px;border-radius:8px;font-size:.82rem;font-weight:650;overflow-wrap:anywhere}
.tip span{display:block;color:var(--text);font:600 .85rem ui-monospace,monospace}
.red{background:#582637;color:#ffd2da}.black{background:#1d2938;color:#cfddf0;border:1px solid #6b819a}
.package{border:2px solid #5281a0;border-inline-width:7px;border-radius:8px;padding:8px;color:var(--blue);font:700 .78rem ui-monospace,monospace;text-align:center}
.readout{font:700 1.65rem ui-monospace,monospace;color:var(--blue)}.pass{color:var(--pass)}.fail{color:var(--fail)}
.fixture input[type=checkbox]{width:auto;min-height:auto}.fixture .actions,.flex{display:flex;flex-wrap:wrap;gap:10px;align-items:center;margin:8px 0}
.steps{padding-left:1.4em;margin:10px 0}.steps li{margin:0 0 9px;color:var(--muted)}.steps strong{color:var(--text)}
/* --- mapa ATX --- */
.atx{border:2px solid #5281a0;border-radius:14px;padding:16px 16px 18px;background:var(--panel2);margin:14px 0;max-width:700px;position:relative}
.latch{width:110px;margin:-30px auto 10px;text-align:center;font:700 .62rem ui-monospace,monospace;letter-spacing:.06em;color:var(--muted);
border:2px solid #5281a0;border-bottom:0;border-radius:10px 10px 0 0;background:var(--panel);padding:3px 6px}
.atx-row{display:grid;grid-template-columns:repeat(12,minmax(0,1fr));gap:5px}
.atx-row+.atx-row{margin-top:6px}
.pin{display:flex;flex-direction:column;align-items:center;justify-content:center;gap:3px;min-height:46px;padding:3px 2px;font:700 .8rem ui-monospace,monospace}
.pin i{width:13px;height:13px;border-radius:50%;background:var(--c,#55657a);border:1px solid #0b1520}
.pin i.hollow{background:repeating-linear-gradient(45deg,#33465c 0 3px,transparent 3px 6px)}
.pin.sel{outline:2px solid var(--blue);outline-offset:-2px;border-color:var(--blue);background:#1d4a63}
.pin.lit{border-color:var(--c,#8ce4ff)}.pin.fade{opacity:.25}
.chips{display:flex;flex-wrap:wrap;gap:6px;margin:10px 0}
.chips button{display:flex;align-items:center;gap:7px;min-height:38px;font-size:.8rem;padding:5px 11px}
.chips button[aria-pressed=true]{border-color:var(--blue);background:#19364a}
.chips i,.swatch{display:inline-block;width:12px;height:12px;border-radius:50%;background:var(--c,#55657a)}
.detail{min-height:2.4em;color:var(--text)}
#rail-rows button{min-height:34px;font-size:.85rem;padding:4px 8px}
@media(max-width:940px){
 .shell{grid-template-columns:1fr;gap:16px}
 aside{position:static}
 .menu{display:flex;overflow-x:auto;padding-bottom:4px}
 .menu a{white-space:nowrap}
 .grid2{grid-template-columns:1fr}
}
</style>
<div class="shell">
<aside>
 <div class="brand"><i></i><div><strong>OpenOSC</strong><small>Diagnostyka płyt</small></div></div>
 <nav class="menu" aria-label="Sekcje strony">
  <a href="#part"><svg viewBox="0 0 24 24"><rect x="7" y="7" width="10" height="10" rx="2"/><path d="M10 3v4M14 3v4M10 17v4M14 17v4M3 10h4M3 14h4M17 10h4M17 14h4"/></svg>Biblioteka elementów</a>
  <a href="#atx"><svg viewBox="0 0 24 24"><rect x="3" y="8" width="18" height="8" rx="2"/><path d="M7 11h.01M11 11h.01M15 11h.01M7 13h.01M11 13h.01M15 13h.01"/></svg>Mapa ATX 24-pin</a>
  <a href="#psu"><svg viewBox="0 0 24 24"><path d="M13 3 5 13h5l-1 8 8-10h-5z"/></svg>Test zasilacza poza płytą</a>
  <a href="#rails"><svg viewBox="0 0 24 24"><path d="M3 12h4l2-6 3 12 2-8 2 2h5"/></svg>Linie i punkty testowe</a>
  <a href="#sheets"><svg viewBox="0 0 24 24"><path d="M4 5a2 2 0 0 1 2-2h13v18H6a2 2 0 0 1-2-2z"/><path d="M8 7h7M8 11h7"/></svg>Karty katalogowe</a>
  <a href="#log"><svg viewBox="0 0 24 24"><rect x="6" y="4" width="12" height="17" rx="2"/><path d="M9 4.5V3h6v1.5M9 10h6M9 14h4"/></svg>Karta pomiarów<span class="count" id="log-count" hidden></span></a>
 </nav>
 <div class="side-links"><a href="/">Ustawienia ESP32</a><a href="/battery-soc">Battery SoC</a><a href="/panel/">Panel pomiarowy</a></div>
</aside>
<main>
 <p class="safety"><svg viewBox="0 0 24 24"><path d="M12 3 2 20h20zM12 9v5M12 17h.01"/></svg>
 <span><strong>Pomiar na odłączonej płycie.</strong> Rozłącz zasilacz, kabel sieciowy, akumulator i baterię RTC, jeśli producent to przewiduje. Przed Ω lub testem diody sprawdź brak napięcia na badanym punkcie. Napięcia w mapie ATX to oznaczenia linii, nie punktowy schemat płyty.</span></p>
 <header><p class="kicker">PC-Laptop Motherboard</p><h1 id="view-title"></h1><p id="view-desc"></p></header>

 <section class="view" id="view-part">
  <div class="card"><h2>Biblioteka elementów</h2>
   <div class="grid2">
    <div>
     <div class="fields">
      <label class="field">Filtr <input id="filter" type="search" placeholder="np. MOSFET, cewka, BIOS"></label>
      <label class="field">Element <select id="part"></select></label>
     </div>
     <dl><dt>Tryb ZOYI</dt><dd id="method"></dd>
     <dt>Przyłóż sondy</dt><dd id="probes"></dd>
     <dt>Jak czytać wynik</dt><dd id="meaning"></dd></dl>
     <a id="reference" target="_blank" rel="noopener noreferrer" hidden>Dokumentacja producenta ↗</a>
    </div>
    <div class="fixture" aria-labelledby="guided-title">
     <h3 id="guided-title">Pomiar prowadzony</h3>
     <p id="step"></p>
     <div class="probe-map" aria-label="Schemat elektryczny punktów sond">
      <div class="tip red">Czerwona <span id="red-tip"></span></div>
      <div class="package" id="package"></div>
      <div class="tip black">Czarna <span id="black-tip"></span></div>
     </div>
     <p>Schemat funkcji pinów. Fizyczne położenie sprawdź w karcie konkretnego układu.</p>
     <div class="actions"><button type="button" id="next-step">Następny krok</button><button type="button" id="meter-connect">Połącz z ZOYI</button><button type="button" id="capture" disabled>Zapisz krok</button></div>
     <output class="readout" id="live-reading">—</output>
     <p id="meter-status" role="status">Ustaw miernik na tryb podany w instrukcji.</p>
     <div class="fields">
      <label><input type="checkbox" id="isolated"> Element odizolowany od reszty obwodu</label>
      <label class="field">Minimum (jednostka odczytu) <input id="minimum" type="number" step="any" min="0"></label>
      <label class="field">Maksimum (jednostka odczytu) <input id="maximum" type="number" step="any" min="0"></label>
     </div>
     <p id="verdict" aria-live="polite">Brak wyniku</p><p id="captured"></p>
    </div>
   </div></div>
 </section>

 <section class="view" id="view-atx" hidden>
  <div class="card"><h2>Mapa ATX 24-pin</h2>
   <p>Widok od strony styków: zatrzask u góry, <strong>górny rząd to piny 13–24</strong>, dolny 1–12 (liczone od lewej). Kliknij pinezkę, filtr kolorów albo nazwę linii w tabeli.</p>
   <div class="atx" aria-label="Złącze ATX 24-pin, widok od strony styków"><div class="latch">zatrzask</div><div class="atx-row" id="atx-high"></div><div class="atx-row" id="atx-low"></div></div>
   <div class="chips" id="chips" aria-label="Filtry linii"></div>
   <p id="pin-detail" class="detail" aria-live="polite"></p>
   <p><button type="button" id="pin-save" disabled>Przenieś wybrany pin do karty pomiarów</button></p>
   <table><thead><tr><th>Linia</th><th>Kabel</th><th>Piny</th><th>Nominalnie</th><th>Zakres</th><th>Pomiar V DC</th></tr></thead><tbody id="rail-rows"></tbody></table>
   <p>Obracając złącze (widok od strony kabli) numeracja lustrzana jest poziomo. Orientację potwierdzaj po kwadratowym otworze pinu 1 i zatrzasku. Pin 20 bywa oznaczany NC albo występuje jako klucz.</p>
   <p>ATX jest osobnym standardem od ATX12VO i złączy OEM. EPS/CPU i PCIe mają inne przypisania. W laptopach użyj schematu konkretnej rewizji płyty.</p>
   <a href="https://edc.intel.com/content/www/br/pt/design/ipla/software-development-platforms/client/platforms/alder-lake-desktop/atx-version-3-0-multi-rail-desktop-platform-power-supply-design-guide/2.1/2.1a/main-power-connector-required/" target="_blank" rel="noopener noreferrer">Tabela i rysunek Intel ↗</a>
   <p><a href="https://www.intel.com/content/dam/www/public/us/en/documents/design-guides/resellers-power-supply-design-guide-changes.pdf#page=34" target="_blank" rel="noopener noreferrer">Dokumentacja złączy CPU, PCIe i SATA ↗</a></p></div>
 </section>

 <section class="view" id="view-psu" hidden>
  <div class="card"><h2>Test zasilacza poza płytą</h2><ol class="steps">
   <li>Odłącz wtyczkę ATX od płyty. Zasilacz zostaw podłączony do gniazda sieciowego.</li>
   <li>Zmierz <strong>fioletowy pin 9 (+5 VSB)</strong> względem czarnego (np. 15): powinno być 4,75–5,25 V nawet przed startem.</li>
   <li>Żeby uruchomić zasilacz, połącz <strong>pin 16 (PS_ON#, zielony)</strong> z <strong>COM (15 albo 17, czarny)</strong> — najlepiej przez rezystor 22–47 Ω/5 W albo żarówkę 12 V, nie gołym drutem.</li>
   <li>Po starcie zmierz resztę linii w mapie ATX; <strong>szary pin 8 (PW_OK)</strong> powinien dać około 5 V.</li>
   <li>Wentylator może stać w trybie ECO — obrót zobaczysz dopiero pod obciążeniem.</li>
   <li>Mostek nie omija zabezpieczeń: zwarta linia nadal wyłączy PSU. Napiętych linii nie sprawdzaj w trybie Ω ani testu diody.</li>
  </ol><p>Niebieski pin 14 (−12 V) w nowych zasilaczach bywa pusty — linia jest wycofywana ze specyfikacji.</p></div>
 </section>

 <section class="view" id="view-rails" hidden>
  <div class="card"><h2>Linie i punkty testowe</h2>
   <p>Na odłączonej płycie wybierz Ω. Czarną sondę przyłóż do punktu GND potwierdzonego w schemacie, czerwoną do potwierdzonego TP wybranej linii. Zapisz ustabilizowany odczyt. Porównuj z tą samą rewizją płyty w jednakowych warunkach.</p>
   <div class="fields"><label class="field">Obszar płyty <select id="rail"><option value="pc">PC · wejście ATX i VRM</option><option value="laptop">Laptop · wejście i zasilanie standby</option><option value="logic">Pamięć, EC, BIOS i złącza</option></select></label><p id="rail-detail"></p></div>
   <p>Niska rezystancja VCORE bywa normalna. Buzzer nie rozstrzyga o zwarciu, podobnie jak wolno zmieniający się odczyt przy ładowaniu kondensatorów przez miernik.</p></div>
 </section>

 <section class="view" id="view-sheets" hidden>
  <div class="card"><h2>Karty katalogowe</h2>
   <form id="search" action="https://www.google.com/search" target="_blank" rel="noopener noreferrer">
    <div class="fields"><label class="field">Producent <input id="brand" maxlength="60" placeholder="np. Texas Instruments"></label>
    <label class="field">Oznaczenie lub model płyty <input id="model" required maxlength="100" placeholder="np. TPS51225 albo kod płyty i rewizja"></label>
    <input id="query" type="hidden" name="q"></div>
    <button>Szukaj dokumentacji ↗</button></form>
   <p>Porównaj obudowę, oznaczenie pinu 1 i wariant układu z dokumentacją. Krótki kod SMD może pasować do kilku części.</p></div>
 </section>

 <section class="view" id="view-log" hidden>
  <div class="card"><h2>Karta pomiarów</h2>
   <form id="log"><div class="fields">
    <label class="field">Punkt / element <input id="point" required maxlength="80" placeholder="np. TP14 / VCORE"></label>
    <label class="field">Odczyt z jednostką <input id="value" required maxlength="40" placeholder="np. 8,2 Ω"></label></div>
    <div class="flex"><button>Zapisz odczyt</button><button type="button" id="export" disabled>Pobierz CSV</button><button type="button" id="clear-log" hidden>Wyczyść kartę</button></div></form>
   <p id="log-status" role="status"></p>
   <table><thead><tr><th>Punkt</th><th>Odczyt</th><th>Akcja</th></tr></thead><tbody id="rows"></tbody></table></div>
 </section>

 <footer>Numery pinów układów ustalaj według karty konkretnego modelu. Wynik w układzie obejmuje również elementy połączone równolegle.</footer>
</main>
</div>
<script>
const el = id => document.getElementById(id);
// --- router widoków (#hash) ---
const viewMeta={
 part:['Biblioteka elementów','Tryb miernika, punkty sond i interpretacja dla typowych elementów. „Pomiar prowadzony” łączy się z ZOYI i pokazuje odczyt na żywo.'],
 atx:['Mapa ATX 24-pin','Realny układ pinów na wtyczce: rząd 13–24 na górze, 1–12 na dole. Kolory kropki = kolory przewodów ATX.'],
 psu:['Test zasilacza poza płytą','Kolejność czynności dla sprawdzenia PSU bez podłączonej płyty — najpierw napięcia, potem mostek PS_ON.'],
 rails:['Linie i punkty testowe','Rezystancja do masy na odłączonej płycie, krok po obszarach: PC, laptop, logika.'],
 sheets:['Karty katalogowe','Szukanie dokumentacji producenta po oznaczeniu układu lub kodzie płyty.'],
 log:['Karta pomiarów','Spis odczytów z tej sesji w tej przeglądarce. Eksport do CSV z przecinkiem jako separator.']
};
const viewOrder=['part','atx','psu','rails','sheets','log'];
function showView(){
 const key=location.hash.slice(1), view=viewMeta[key]?key:'part';
 for(const k of viewOrder){
  const section=el('view-'+k);
  section.hidden=k!==view;
  if(k===view){section.classList.remove('enter');void section.offsetWidth;section.classList.add('enter');}
 }
 document.querySelectorAll('.menu a').forEach(a=>a.setAttribute('aria-current',a.getAttribute('href')==='#'+view?'page':'false'));
 el('view-title').textContent=viewMeta[view][0];
 el('view-desc').textContent=viewMeta[view][1];
 document.title=viewMeta[view][0]+' · OpenOSC';
}
addEventListener('hashchange',showView);
// --- biblioteka elementów ---
const parts = [
 ['MOSFET · N/P','Test diody / Ω','Między D i S w obu kierunkach. Piny G, D i S ustal w karcie obudowy.','Dioda ciała jest kierunkowa. Dla typowego NMOS jej anoda jest na S, dla PMOS na D. Połączenia płyty mogą maskować wynik.'],
 ['Rezystor / zworka','Ω','Po jednej sondzie na każdy pad.','Porównaj z oznaczeniem. Ścieżki równoległe mogą zaniżyć wynik.'],
 ['Bocznik prądowy','Ω','Po jednej sondzie na każdy koniec bocznika.','Zwykły DMM często nie rozróżni miliomów od rezystancji przewodów.'],
 ['Kondensator MLCC','Ω','Po jednej sondzie na każdy pad po potwierdzeniu braku napięcia.','Stały niski wynik dotyczy całej szyny. Sam pomiar nie wskazuje uszkodzonego kondensatora.'],
 ['Kondensator elektrolityczny / polimerowy','Pojemność · element odizolowany','Sondy na wyprowadzenia C. Zachowaj biegunowość, jeśli wskazuje ją instrukcja miernika.','Pomiar pojemności wlutowanego elementu obejmuje obwody równoległe.'],
 ['Dioda prostownicza / Schottky','Test diody','Czerwona do anody, czarna do katody, potem zamień sondy.','Spadek zależy od typu i prądu testowego. W obwodzie mogą istnieć inne ścieżki.'],
 ['Dioda TVS / Zenera','Test diody','Najpierw ustal wariant jedno- lub dwukierunkowy. Zmierz w obu kierunkach między padami.','DMM pozwala szukać zwarcia. Napięcie przebicia odczytaj z karty.'],
 ['Bezpiecznik / PTC','Ciągłość / Ω','Po jednej sondzie na każde wyprowadzenie.','Przerwa na bezpieczniku jest wskazówką. PTC może mieć zależną od temperatury rezystancję.'],
 ['Cewka / ferryt','Ciągłość / Ω','Po jednej sondzie na każdy pad.','Niska rezystancja DC bywa prawidłowa. Ten test nie określa indukcyjności.'],
 ['Przycisk POWER','Ciągłość','Na zweryfikowane styki przełącznika przy odłączonym złączu.','Porównaj odczyt dla wciśniętego i zwolnionego przycisku.'],
 ['Regulator buck / VRM','Ω względem GND','Czarna na GND, czerwona na potwierdzony punkt VOUT po stronie wyjściowej dławika, zgodnie ze schematem.','VCORE bywa niskoomowe. SW i VOUT to różne punkty.','https://www.ti.com/product/TPS51225'],
 ['Stabilizator LDO','Ω względem GND','Czarna na GND, czerwona kolejno na zweryfikowane VIN i VOUT.','Rozkład pinów zależy od modelu. Porównaj z dokumentacją i sprawną płytą.'],
 ['Kontroler ładowania','Ω względem GND','Czarna na GND, czerwona na oznaczone punkty wejścia i szyny systemowej.','Kolejność zasilania i wartości nominalne są właściwe dla modelu.','https://www.ti.com/product/BQ24780S'],
 ['Układ EC / Super I/O','Ω względem GND','Czarna na GND, czerwona na punkt zasilania wskazany w schemacie.','DMM może wychwycić zwarcie zasilania. Diagnostyka sekwencji wymaga dokumentacji płyty.'],
 ['Pamięć SPI BIOS','Ω względem GND','Czarna na GND, czerwona na potwierdzony punkt VCC.','Podobne układy występują w wariantach 1,8 V i 3,3 V. Sprawdź pełny numer części.'],
 ['Kwarc / oscylator','Oględziny','Sprawdź obudowę i pady. Identyfikuj punkty według oznaczenia.','Multimetr nie potwierdzi pracy oscylatora.'],
 ['Złącze DC-IN / USB-C','Ciągłość ścieżki','Użyj dostępnych punktów testowych wskazanych w schemacie, między złączem a zabezpieczeniem.','Układ negocjacji USB-C zależy od kontrolera. Nie zwieraj styków złącza.'],
 ['Gniazdo DIMM / SO-DIMM','Ω względem GND','Użyj oznaczonego punktu zasilania pamięci, nie styków złącza.','Szyny DDR różnią się zależnie od generacji i modelu.']
];
// Function IDs and SI values match SYST:DMM:RES?.
const twoPad=(symbol,mode,left='Pad 1',right='Pad 2')=>({symbol,steps:[[mode,left,right]]});
const groundTest=symbol=>twoPad(symbol,2,'TP szyny','GND');
const plans=[
 {symbol:'MOSFET',steps:[[4,'S (N) / D (P)','D (N) / S (P)'],[4,'D (N) / S (P)','S (N) / D (P)']]},
 twoPad('R',2),twoPad('Rshunt',2),twoPad('MLCC',2),twoPad('C',5,'C+','C−'),
 {symbol:'DIODA',steps:[[4,'Anoda','Katoda'],[4,'Katoda','Anoda']]},
 {symbol:'TVS',steps:[[4,'Pad 1','Pad 2'],[4,'Pad 2','Pad 1']]},
 twoPad('F / PTC',2),twoPad('L',2),twoPad('SW',2),groundTest('VRM'),groundTest('LDO'),groundTest('CHG'),
 groundTest('EC'),groundTest('SPI'),null,twoPad('DC-IN',2,'TP wejścia','TP zabezp.'),groundTest('DDR')
];
const modes={2:['Rezystancja','Ω',1],4:['Test diody','V',1],5:['Pojemność','µF',1e6]};
let step=0, live, captures=[], socket, timer, watchdog, previousSample, blockedSample;
const currentPlan=()=>plans[Number(el('part').value)];
function evaluation(value){
 const min=el('minimum').valueAsNumber,max=el('maximum').valueAsNumber;
 if(!el('isolated').checked||!Number.isFinite(min)||!Number.isFinite(max)||min<0||max<min)
  return 'NIEROZSTRZYGAJĄCY · wymagane odizolowanie i zakres z dokumentacji';
 if(value===null)return 'NIEROZSTRZYGAJĄCY · OL wymaga interpretacji dla tego kroku';
 return value>=min&&value<=max?'PASS · w zakresie kroku':'FAIL · poza zakresem kroku';
}
function paintReading(){
 const plan=currentPlan(),mode=plan?.steps[step]?.[0],units=modes[mode];
 const valid=live&&live.mode===mode&&live.key!==blockedSample;
 const value=valid?(live.value===null?null:live.value*units[2]):undefined;
 const range=el('minimum').valueAsNumber+'…'+el('maximum').valueAsNumber;
 const label=value===undefined?'—':value===null?'OL':new Intl.NumberFormat('pl',{maximumSignificantDigits:6}).format(value)+' '+units[1];
 const verdict=value===undefined?'Brak wyniku':evaluation(value);
 el('live-reading').textContent=label;
 el('verdict').textContent=verdict;
 el('verdict').className=verdict.startsWith('PASS')?'pass':verdict.startsWith('FAIL')?'fail':'';
 el('capture').disabled=value===undefined;
 return {label,verdict,range};
}
function renderStep(){
 const plan=currentPlan(),item=plan?.steps[step];
 blockedSample=previousSample;
 for(const id of ['minimum','maximum'])el(id).value='';
 el('step').textContent=item?'Krok '+(step+1)+' z '+plan.steps.length+' · '+modes[item[0]][0]:'Dla tego elementu wybierz oględziny lub przejdź do dokumentacji.';
 el('package').textContent=plan?.symbol||'—';
 el('red-tip').textContent=item?.[1]||'—';
 el('black-tip').textContent=item?.[2]||'—';
 el('next-step').disabled=!plan||plan.steps.length<2;
 el('captured').textContent=captures.filter(Boolean).join(' | ');
 paintReading();
}
el('next-step').onclick=()=>{step=(step+1)%currentPlan().steps.length;renderStep();};
for(const id of ['minimum','maximum','isolated'])el(id).oninput=paintReading;
el('capture').onclick=()=>{
 if(el('capture').disabled)return;
 const {label,verdict}=paintReading();
 captures[step]='Krok '+(step+1)+': '+label+' · '+verdict;
 el('captured').textContent=captures.filter(Boolean).join(' | ');
};
function parseReading(line){
 const fields=line.trim().split(',');
 if(fields.length!==11)return;
 const [fn,number,health,,,,,hold,relative,sequence,stamp]=fields;
 const mode=Number(fn);
 if(!modes[mode]||hold!=='0'||relative!=='0'||!Number(stamp))return;
 const value=health==='6'?null:health==='0'&&number?Number(number):NaN;
 if(value!==null&&!Number.isFinite(value))return;
 return {mode,value,key:fn+'/'+sequence+'/'+stamp};
}
el('meter-connect').onclick=()=>{
 if(socket){socket.close();return;}
 if(location.protocol==='file:'){
  el('meter-status').textContent='Połączenie z ZOYI jest dostępne na stronie modułu ESP32.';return;
 }
 const address=new URL('/scpi',location.href);
 address.protocol='ws:';address.port='5026';
 const ws=socket=new WebSocket(address),decoder=new TextDecoder();
 let buffer='',waiting=false,timedOut=false;
 function timeout(){timedOut=true;ws.close(4000);}
 function query(){
  if(ws.readyState!==WebSocket.OPEN)return;
  waiting=true;ws.send('SYST:DMM:RES?\n');watchdog=setTimeout(timeout,3500);
 }
 function status(message){el('meter-status').textContent=message;}
 status('Łączenie…');el('meter-connect').textContent='Rozłącz ZOYI';
 watchdog=setTimeout(timeout,3500);ws.binaryType='arraybuffer';
 ws.onopen=()=>{clearTimeout(watchdog);query();};
 ws.onmessage=event=>{
  if(!waiting)return;
  buffer+=typeof event.data==='string'?event.data:decoder.decode(event.data,{stream:true});
  if(buffer.length>1024){ws.close(4001);return;}
  const end=buffer.indexOf('\n');if(end<0)return;
  waiting=false;clearTimeout(watchdog);
  live=parseReading(buffer.slice(0,end));
  if(live)previousSample=live.key;
  status(live?.mode===currentPlan()?.steps[step]?.[0]&&live?'Odczyt na żywo z ZOYI':'Ustaw wymagany tryb. Wyłącz HOLD i REL, jeśli są włączone.');
  paintReading();
  buffer='';timer=setTimeout(query,350);
 };
 ws.onclose=event=>{
  clearTimeout(timer);clearTimeout(watchdog);socket=live=previousSample=blockedSample=undefined;
  el('meter-connect').textContent='Połącz z ZOYI';
  status(timedOut?'Brak odpowiedzi ZOYI. Sprawdź usługę SCPI WebSocket.':event.wasClean?'Rozłączono.':'Sprawdź usługę SCPI WebSocket i zamknij innych klientów.');
  paintReading();
 };
};
addEventListener('pagehide',()=>socket?.close());
function renderPart(){
 step=0;captures=[];el('isolated').checked=false;renderStep();
 const part=parts[Number(el('part').value)];
 const link=el('reference');
 for(const [i,id] of ['method','probes','meaning'].entries())el(id).textContent=part?.[i+1]||'—';
 link.hidden=!part?.[4];
 if(part?.[4])link.href=part[4];
}
el('filter').oninput=()=>{
 const field=el('part'),previous=field.value,query=el('filter').value.trim().toLocaleLowerCase('pl');
 field.replaceChildren();
 parts.forEach(([name],index)=>{if(name.toLocaleLowerCase('pl').includes(query))field.add(new Option(name,index));});
 if([...field.options].some(option=>option.value===previous))field.value=previous;
 renderPart();
};
el('part').onchange=renderPart;
el('filter').oninput();
// --- mapa ATX 24-pin ---
// Specyfikacja ATX12V: kolory przewodów, tolerancje i numery pinów.
// Układ graficzny: rząd górny 13–24, dolny 1–12, liczone od lewej przy widoku od strony styków.
const atxRails={
 '+3,3 V':{c:'#ff9a3d',wire:'pomarańczowy',nom:'3,3 V',tol:'3,135–3,465 V',measure:'piny 1 / 2 / 12 / 13 ↔ COM'},
 '+5 V':{c:'#ff5c63',wire:'czerwony',nom:'5 V',tol:'4,75–5,25 V',measure:'piny 4 / 6 / 21 / 22 / 23 ↔ COM'},
 '+12 V':{c:'#ffd23f',wire:'żółty',nom:'12 V',tol:'11,40–12,60 V',measure:'piny 10 / 11 ↔ COM'},
 '−12 V':{c:'#4da3ff',wire:'niebieski',nom:'−12 V',tol:'−10,8…−13,2 V',measure:'pin 14 ↔ COM'},
 '+5 VSB':{c:'#c084fc',wire:'fioletowy',nom:'5 V czuwania',tol:'4,75–5,25 V',measure:'pin 9 ↔ COM, także bez włączonego PSU'},
 'PS_ON#':{c:'#4ade80',wire:'zielony',nom:'start PSU',tol:'logika 5 / 3,3 V',measure:'pin 16 ↔ COM przez rezystor'},
 'PW_OK':{c:'#cbd5e1',wire:'szary',nom:'ok. 5 V po starcie',tol:'brak = PSU niepotwierdzony',measure:'pin 8 ↔ COM'},
 'COM':{c:'#64748b',wire:'czarny',nom:'0 V (masa)',tol:'—',measure:'3 / 5 / 7 / 15 / 17 / 18 / 19 / 24'},
 'NC':{c:'',wire:'—',nom:'—',tol:'—',measure:'pusty otwór lub klucz'}
};
const atxPins=[
 ['+3,3 V',''],['+3,3 V',''],['COM',''],['+5 V',''],['COM',''],['+5 V',''],['COM',''],
 ['PW_OK','Sygnał poprawności zasilania z PSU. Pojawia się po starcie.'],
 ['+5 VSB','Linia czuwania — jest pod napięciem od razu po włączeniu kabla sieciowego.'],
 ['+12 V',''],['+12 V','W starszych kablach na niebiesko.'],
 ['+3,3 V','Sense: wyprowadzenie pomiarowe linii 3,3 V, zwykle brązowy kabel.'],
 ['+3,3 V','Sense: wyprowadzenie pomiarowe linii 3,3 V, zwykle brązowy kabel.'],
 ['−12 V','Linia wycofywana; w nowych zasilaczach bywa nieobsadzona.'],
 ['COM',''],['PS_ON#','Wejście sterujące PSU, aktywne stanem niskim. Mostek do COM uruchamia zasilacz.'],
 ['COM',''],['COM',''],['COM',''],
 ['NC','Brak połączenia w aktualnej tabeli ATX.'],
 ['+5 V',''],['+5 V',''],['+5 V',''],['COM','']
];
let selectedPin=0;
function atxButton(n){
 const [line]=atxPins[n-1],rail=atxRails[line];
 const button=document.createElement('button');
 button.type='button';button.className='pin';button.dataset.pin=n;
 if(rail.c)button.style.setProperty('--c',rail.c);
 const dot=document.createElement('i');
 if(!rail.c)dot.className='hollow';
 button.append(dot,document.createTextNode(String(n)));
 button.title='Pin '+n+' · '+line+' · '+rail.wire;
 button.onclick=()=>showPin(n);
 return button;
}
for(let n=13;n<=24;n++)el('atx-high').append(atxButton(n));
for(let n=1;n<=12;n++)el('atx-low').append(atxButton(n));
function markLine(line){
 const set=new Set(atxPins.flatMap((pin,index)=>pin[0]===line?index+1:[]));
 document.querySelectorAll('.atx-row .pin').forEach(button=>{
  const on=line==='ALL'||set.has(Number(button.dataset.pin));
  button.classList.toggle('lit',line!=='ALL'&&on);
  button.classList.toggle('fade',line!=='ALL'&&!on);
 });
 document.querySelectorAll('#chips button').forEach(button=>button.setAttribute('aria-pressed',String(button.dataset.rail===line)));
 return set;
}
function showPin(n){
 selectedPin=n;
 document.querySelectorAll('.atx-row .pin').forEach(button=>button.classList.toggle('sel',Number(button.dataset.pin)===n));
 const [line,note]=atxPins[n-1],rail=atxRails[line];
 el('pin-detail').textContent='Pin '+n+' · '+(n<=12?'rząd dolny':'rząd górny')+', kolumna '+((n-1)%12+1)+
  ' od lewej · '+line+' · kabel: '+rail.wire+(note?' · '+note:'')+
  (line==='COM'||line==='NC'?'':' · Zmierz V DC: '+rail.measure+' · zakres '+rail.tol);
 el('pin-save').disabled=false;
}
function filterRail(line){
 const set=markLine(line);
 if(line==='ALL'){el('pin-detail').textContent='Wszystkie piny widoczne. Kliknij pinezkę, filtr albo nazwę linii w tabeli.';return;}
 const first=[...set][0];if(first)showPin(first);
}
for(const [line,rail] of Object.entries(atxRails)){
 const button=document.createElement('button');
 button.type='button';button.dataset.rail=line;
 const dot=document.createElement('i');
 if(rail.c)dot.style.setProperty('--c',rail.c);else dot.className='hollow';
 button.append(dot,line);
 button.onclick=()=>filterRail(line);
 el('chips').append(button);
}
const showAll=document.createElement('button');
showAll.type='button';showAll.dataset.rail='ALL';showAll.textContent='Wszystkie';
showAll.onclick=()=>filterRail('ALL');el('chips').append(showAll);
for(const [line,rail] of Object.entries(atxRails)){
 const numbers=atxPins.map((pin,index)=>pin[0]===line?index+1:0).filter(Boolean);
 const row=document.createElement('tr');
 const name=document.createElement('td'),filter=document.createElement('button');
 filter.type='button';filter.textContent=line;filter.onclick=()=>filterRail(line);name.append(filter);
 const wire=document.createElement('td'),swatch=document.createElement('span');
 swatch.className='swatch';if(rail.c)swatch.style.setProperty('--c',rail.c);
 wire.append(swatch,document.createTextNode(' '+rail.wire));
 const cells=[numbers.join(' / '),rail.nom,rail.tol,rail.measure];
 row.append(name,wire,...cells.map(text=>{const cell=document.createElement('td');cell.textContent=text;return cell;}));
 el('rail-rows').append(row);
}
el('pin-save').onclick=()=>{
 if(!selectedPin)return;
 const line=atxPins[selectedPin-1][0];
 el('point').value='ATX pin '+selectedPin+' · '+line;
 el('value').value='';
 el('log-status').textContent='Wpisz odczyt V DC (czarna sonda na COM) i zapisz pomiar.';
 location.hash='log';
 el('value').focus();
};
showPin(1);
// --- linie i punkty testowe ---
const railNotes={
 pc:'Zacznij od identyfikacji ATX +12 V, +5 V, +3,3 V i +5 VSB. Osobno sprawdź punkty wejścia EPS/CPU i wyjścia VRM.',
 laptop:'Odszukaj DC-IN lub wejście USB-C, zabezpieczenie wejścia i szynę systemową. Linie +3VALW i +5VALW spotyka się w części płyt.',
 logic:'Sprawdź na schemacie oznaczenia szyn EC, SPI BIOS, pamięci i złącza. Wybierz dostępne punkty testowe przy kondensatorach odsprzęgających.'
};
el('rail').onchange=()=>{el('rail-detail').textContent=railNotes[el('rail').value];};
el('rail').onchange();
// --- karty katalogowe ---
el('search').onsubmit=event=>{
 const model=el('model');
 model.value=model.value.trim();if(!model.reportValidity()){event.preventDefault();return;}
 el('query').value=[el('brand').value.trim(),model.value,'datasheet'].filter(Boolean).join(' ');
};
// --- karta pomiarów ---
const key='openosc-board-log';
let records=[];
try {
 const saved=JSON.parse(localStorage.getItem(key));
 if(Array.isArray(saved))records=saved.filter(row=>Array.isArray(row)&&row.length===2&&row.every(item=>typeof item==='string')).slice(0,100);
} catch {}
function renderLog(){
 const table=el('rows');
 table.replaceChildren();
 records.forEach(([point,value],index)=>{
  const row=table.insertRow();
  row.insertCell().textContent=point;row.insertCell().textContent=value;
  const remove=document.createElement('button');
  remove.className='remove';remove.textContent='Usuń';remove.type='button';
  remove.onclick=()=>{records.splice(index,1);save();};row.insertCell().append(remove);
 });
 el('export').disabled=!records.length;
 el('clear-log').hidden=!records.length;
 const count=el('log-count');
 count.hidden=!records.length;count.textContent=String(records.length);
}
function save(){
 try {localStorage.setItem(key,JSON.stringify(records));el('log-status').textContent='Dziennik zapisany w tej przeglądarce.';}
 catch {el('log-status').textContent='Dziennik dostępny w tej karcie. Możesz pobrać CSV.';}
 renderLog();
}
el('log').onsubmit=event=>{
 event.preventDefault();
 const fields=[el('point'),el('value')];
 for(const field of fields){field.value=field.value.trim();if(!field.reportValidity())return;}
 if(records.length>=100){el('log-status').textContent='Limit 100 wpisów. Wyeksportuj dziennik lub usuń wybrane wpisy.';return;}
 records.push(fields.map(field=>field.value));
 event.currentTarget.reset();save();
};
el('clear-log').onclick=()=>{
 if(!records.length)return;
 if(!confirm('Usunąć wszystkie '+records.length+' wpisów karty pomiarów?'))return;
 records=[];save();
};
el('export').onclick=()=>{
 const cell=text=>'"'+(/^[\s]*[=+@-]/.test(text)?"'":"")+text.replaceAll('"','""')+'"';
 const blob=new Blob(['\uFEFF','Punkt;Odczyt\r\n',records.map(row=>row.map(cell).join(';')).join('\r\n')],{type:'text/csv;charset=utf-8'});
 const url=URL.createObjectURL(blob),link=document.createElement('a');
 link.href=url;link.download='openosc-pomiary-plyty.csv';link.click();setTimeout(()=>URL.revokeObjectURL(url),1000);
};
renderLog();
showView();
</script></html>)html";
}
