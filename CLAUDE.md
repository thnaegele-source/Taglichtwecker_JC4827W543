# Taglichtwecker JC4827W543 — Projektübergabe / Claude-Code-Kontext

> Diese Datei als `CLAUDE.md` (oder `README.md`) ins Projektverzeichnis legen.
> Sie beschreibt den Stand, die Hardware, die bekannten Stolperfallen und die offenen Aufgaben,
> damit Claude Code (oder jeder andere) ohne Vorgeschichte sofort weiterarbeiten kann.

> **Abgleich bei der Übernahme ins Repo (21.12.2026)** — wo der Text unten abweicht, gilt dies:
> - Der JC4827W543-Code liegt im Hauptverzeichnis. Er hieß in der Übergabe `Taglichtwecker_TOUCHLIB`;
>   die Zuordnung der Ordnernamen in der Tabelle in Abschnitt 1 ist also vertauscht.
> - Der alte TFT_eSPI-Stand liegt unvollständig unter `referenz/tft_espi_alt/` (nur Vorlage).
> - Touch läuft im Code über `TouchLib` (`TOUCH_MODULES_GT911`), nicht über `bb_captouch`.
>   Pins: SDA 8, SCL 4, INT 3, RST 38. Punkt 4 in Abschnitt 4 betrifft einen anderen Codestand.
> - LVGL kommt im Code nicht vor, `drawWiFiStatusScreen()` ist in `WiFi.ino` vorhanden
>   (Punkte 1 und 2 in Abschnitt 4 sind damit im Quelltext erledigt).
> - **Kompiliert** (nur Build geprüft, nicht am Gerät) mit: ESP32-Core 2.0.17, GFX Library for Arduino 1.4.7,
>   TouchLib 0.0.2 (github.com/mmMicky/TouchLib, Commit ccaedcd), Adafruit NeoPixel 1.16.0, RTClib 2.1.4,
>   Adafruit BusIO 1.17.4. FQBN: `esp32:esp32:esp32s3:FlashSize=4M,PSRAM=opi,PartitionScheme=default`.
> - Wecker-, Sunset- und Display-Einstellungen speichert `Settings.ino` in `Preferences` (Namespace `settings`),
>   2 s nach der letzten Berührung. Neue Einstellungen dort in `settingsTable` ergänzen.
> - WLAN und Uhrzeit gleicht `WiFiSync.ino` nicht blockierend im Hintergrund ab (Wiederholung jede Minute, NTP alle 3 h).
>   `syncTimeFromNTP()` liegt jetzt dort. Sommer-/Winterzeit wird in `germanTimeFromUtc()` ohne `setenv/tzset`
>   berechnet: Die manuelle Umstellung (Abschnitt 2) entfällt, Aufgabe 7 ist erledigt.
> - **Neue Oberfläche:** `Ui.h/.cpp` (geglättete Schrift, Milchglas-Karten, Schalter, Stepper), `Panorama.cpp`
>   (Hintergrundfoto, per Tageszeit eingefärbt, Bayer-Dithering gegen Streifen). Alles wird zwischen `uiBegin()` und
>   `uiEnd()` in einen PSRAM-Puffer gezeichnet; `gfx->*` nur noch für die Fehlermeldung ohne PSRAM.
>   Aufgaben 4, 5, 6 und 8 aus Abschnitt 6 sind damit umgesetzt.
> - `Screens.ino`: Menü und Einstellungen, Zeichnen und Bedienen je Bildschirm zusammen (gleiche `UiRect`).
>   `Input.ino` erkennt nur noch Tippen, Halten und Wischen. LED-Verläufe in `Animations.ino`.
> - Display-Einstellungen, Reiter „Bild": Helligkeit (PWM auf `TFT_BL`, `setBacklight()`), Farbe (Sättigung für Foto und
>   Bedienelemente) und Kontrast (nur Foto). `TFT_BL` nicht mehr per `digitalWrite` schalten.
>   Reiter „Zeiten": Nach der Leuchtdauer dimmt `handleBacklight()` am Tag auf `dimBrightness`, nachts geht der Bildschirm aus.
> - Neues Hintergrundfoto: `tools/build_assets.py --photo … --crop … --zoom …`; die Horizontlinie wird nur bei blauem Himmel erkannt.
> - Wetter: `Weather.cpp` (Open-Meteo, Ort in `Preferences` Namespace `weather`, stündlich, Tagesabschnitte),
>   `WeatherHttp.cpp` (HTTPS in eigenem Task), `WeatherScreen.ino` (Leiste und Bildschirme). Die Tastatur in `WiFi.ino` dient auch der Ortssuche.
>   Windpfeil zeigt, wohin der Wind weht; der Text nennt die Herkunft. `uiClearGlass()` = klares Glas, `uiGlass()` = Milchglas.
>   Abschnitte: Früh, Mittag, Abend, Nacht (heute) und „Morgen" = ganzer Folgetag. Der Wetterbildschirm zeigt sie ausführlich
>   für heute oder morgen (`weatherDay()`); zurück geht es dorthin, wo er geöffnet wurde (`weatherFrom`).
> - Wetterstation aus Home Assistant (REST, kein MQTT): `HomeAssistant.cpp` (Abrufe, Sensorzuordnung, Einrichtungsseite, `HistoryParser`),
>   `HaNet.cpp` (HTTP in eigenem Task), `WebPages.cpp` (Webserver, nur solange `SCREEN_HA` oder `SCREEN_UPDATE` offen ist), `WeatherStation.ino` (Bildschirme).
>   Hauptbildschirm nach rechts wischen = Übersicht, dort nach oben = Verlauf (6 h, 24 h, 7 Tage). Adresse, Token und Sensoren liegen
>   in `Preferences` Namespace `ha`. Der Token wird nie angezeigt und nie an eine andere Adresse geschickt.
>   Test gegen ein echtes Home Assistant: `HA_URL=… HA_TOKEN=… tools/sim/run.sh`.
> - Der Programmspeicher ist zu rund 95 % belegt (maximal 1310720 Bytes).
> - Update über WLAN: `Firmware.h/.cpp` (Version, Dateiprüfung, Seite), `WebPages.cpp` (Hochladen), `UpdateScreen.ino`. `FIRMWARE_VERSION` bei jeder
>   Auslieferung ändern. Die neue Version wird erst nach 20 s Laufzeit bestätigt, sonst startet der Bootloader wieder die alte.
>   Nach einem WLAN-Update kann das Programm in `app1` liegen: Per USB auf `0x10000` Geflashtes startet dann erst, wenn zusätzlich
>   `boot_app0.bin` (aus dem ESP32-Core) auf `0xE000` geschrieben wird.
> - Lichttherapie: `LightTherapy.ino`, langsam fließende Farben, Start nur über die Taste „Therapie" auf dem Hauptbildschirm (Nutzerwunsch).
>   Farbsumme je Farbe höchstens 535, damit sie nicht mehr Strom braucht als das Aufwachlicht.
> - Hauptbildschirm: Tasten Links, Licht, Therapie, Wecker, Schlafen, Rechts. `toggleSideLight()` schaltet das Nachtlicht einer Seite,
>   `stopAllLight()` beendet jedes Licht (beide in `Backlight.ino`).
> - Der Mond am Nachthimmel zeigt die echte Phase (`moonPhase()` in `Panorama.cpp`).
> - Vorschau ohne Board: `tools/sim/run.sh` übersetzt den Sketch am PC, klickt sich durch und speichert Bilder.
> - `UiFonts.h`, `UiIcons.h`, `Panorama.h` erzeugt `tools/build_assets.py`; nicht von Hand ändern.

---

## 1. Was das ist

Taglichtwecker (Sonnenaufgangs-/Sonnenuntergangs-Wecker) auf einem **Guition JC4827W543**:
ESP32-S3, 480×272 IPS-Display (QSPI, Controller NV3041A), kapazitiver Touch **GT911**.
Steuert einen **WS2812-LED-Strip (800 LEDs, 400 pro Seite)** als Taglicht/Nachtlicht.

Oberfläche: animierter Himmel (Tageszeit-Farbverlauf, Berge, Sterne, Sonne/Mond),
Uhrzeit/Datum, zwei Buttons (LICHT / SLEEP), Menüs für Zeit, Datum, Wecker, Sonnenaufgang,
Display-Zeitplan, Abendlicht/Sunset und WLAN.

**Wichtig — es gibt zwei Codestände, die nicht vermischt werden dürfen:**

| | Alt (Referenz) | Aktuell (Zielplattform) |
|---|---|---|
| Sketch-Ordner | `Taglichtwecker_TOUCHLIB` | `Taglichtwecker_JC4827W543` |
| Grafik | `TFT_eSPI` (`tft.*`), 320×240 | `Arduino_GFX` (`gfx->*`), 480×272 |
| Touch | `XPT2046` resistiv (SPI) | `GT911` kapazitiv (`bb_captouch`, I2C) |
| Header | `Globals.h` | `Global.h` |
| Zeit | `rtc.now()` direkt | `getCurrentTime()` (RTC **oder** Dummy-Zeit) |

Die Zielplattform ist **JC4827W543 / Arduino_GFX**. Der alte TFT_eSPI-Code ist nur Vorlage
für Layout-Logik (Farbverläufe, Menüführung) und darf **nicht** 1:1 übernommen werden.

---

## 2. Hardware-Fakten (verifiziert)

- **Board:** JC4827W543, ESP32-S3, **4 MB Flash** (nicht 8/16 MB!), mit PSRAM.
- **Display:** 480×272, NV3041A, QSPI, über `Arduino_GFX` / `Arduino_ESP32QSPI`.
- **Touch GT911:** kapazitiv, I2C. Adresse **0x5D** (`GT911_ADDR1`), Lib `bb_captouch`.
  - Touch-Koordinaten in einer früheren Session validiert: X=355, Y=91 trifft sauber.
- **RTC:** **Kein DS3231 onboard.** Ohne externes Modul läuft der Wecker auf Dummy-Zeit
  (Start 12:00) und holt die echte Zeit per **NTP über WLAN**.
- **LED-Strip:** WS2812, 800 LEDs, `LEDS_PER_SIDE 400`, warmweiß `Color(255,147,41)`.
- **Zeitzone:** Deutschland. Aktuell **manuell** auf Winterzeit (UTC+1) gesetzt;
  Sommerzeit = `daylightOffset_sec` von 0 auf 3600 ändern (in `WiFi.ino`, Funktion `syncTimeFromNTP`).

---

## 3. Dateien (aktueller JC4827W543-Stand)

- `Taglichtwecker_JC4827W543.ino` — `setup()`/`loop()`, Display-Init (QSPI), Touch-Init (GT911),
  WLAN-Auto-Connect (sicher, mit 3-s-Timeout).
- `Global.h` — Pins, Konstanten, Screen-IDs, `extern`-Deklarationen, Structs, Funktionsprototypen.
- `Globals.cpp` — Definition aller globalen Variablen.
- `MainScreen.ino` — Himmel/Berge/Sterne/Sonne/Mond, Uhrzeit/Datum, `drawWiFiIcon()`,
  `getSkyColor()` (Farbverlauf), `drawMainScreen()`, `updateMainScreenTime()`.
- `Input.ino` — Touch-Auswertung, Swipes, Button-Handler für alle Screens, WLAN-Menüeinsprung.
- `WiFi.ino` — Scan, Netzwerkliste, **Tastatur (ABC/123-Modi, Shift)**, Verbindung,
  `drawWiFiStatusScreen()`, `connectToWiFi()`, `syncTimeFromNTP()`.
- `Backlight.ino` — Seiten-Buttons (Nachtlicht/Dimmen), `handleBacklight()`,
  `checkAlarmTrigger()`, `checkSunsetTrigger()`, `setNightlight()`.
- weitere Screen-Dateien: Menüs, Zeit, Datum, Wecker, Sunrise, Sunset, Abendlicht, Display.

---

## 4. Aktueller Blocker: es kompiliert nicht

Der zuletzt geschickte Build zeigt, dass die **Bibliotheks-/Core-Versionen nicht zusammenpassen** —
das ist der eigentliche nächste Schritt, nicht noch mehr Feature-Code. Konkret aus den Logs:

1. **`undefined reference to drawWiFiStatusScreen(String)`** → war ein fehlender Funktionskörper.
   In der letzten gelieferten `WiFi.ino` wurde `drawWiFiStatusScreen()` wieder eingefügt;
   **prüfen, ob die Definition wirklich im aktuellen Repo-Stand ist.**

2. **`../../lv_conf.h: No such file or directory`** → **LVGL ist installiert, wird aber gar nicht
   gebraucht.** Das Projekt zeichnet direkt mit `Arduino_GFX`, nicht mit LVGL.
   → `#include <lvgl.h>` / LVGL-Reste aus `Global.h` entfernen **oder** `lv_conf.h` neben den
   `lvgl`-Ordner legen. Sauberer ist: **LVGL raus.**

3. **`Arduino_ESP32RGBPanel(... 20 args ...)` erwartet 34** und
   **`spiFrequencyToClockDiv(spi_t*, uint32_t)` too few arguments** → **ESP32-Core 3.3.6 ist zu neu**
   für die verwendete `GFX_Library_for_Arduino 1.6.4` (bzw. der RGB-Panel-Konstruktor passt nicht).
   → Entweder **ESP32-Core auf 2.0.17 zurück** (dazu passt das übrige Projekt, siehe Boot-Log unten),
   oder GFX-Lib auf eine zum 3.x-Core passende Version heben. **Eine Kombination festnageln.**

4. **`GT911_I2C_ADDR` / `CAPTOUCH_SUCCESS` not declared** (Vorschläge: `GT911_ADDR1`, `CT_SUCCESS`)
   und **`getSamples(TouchInfo*)` vs `TOUCHINFO*`** → Touch-Init nutzt alte Symbolnamen.
   → auf die aktuelle `bb_captouch`-API umstellen: `GT911_ADDR1`, Rückgabe gegen `CT_SUCCESS`,
   Struct `TOUCHINFO ti;` statt `TouchInfo`.

5. **Boot-Log (lief zuletzt durch):** `Display 480x272`, `RTC nicht gefunden → Fallback 12:00`,
   `Touch GT911 … initialisiert`, aber `⚠ Keine Touch-Daten bei getSamples()` und
   `gpio_set_level(227) … error` → Touch-Reset/INT-Pin stimmt noch nicht
   (GPIO 227 ist ungültig → es wird ein falscher/kein Reset-Pin übergeben).

> **Empfohlener erster Schritt in Claude Code:** eine **funktionierende Baseline festlegen** —
> ESP32-Core **2.0.17**, GFX-Lib **1.4.7** (damit lief das Board laut Boot-Log schon),
> `bb_captouch` aktuell, LVGL komplett entfernen. Danach erst Features.

Die früheren `spi_flash: Detected size(4096k) smaller than … header(8192k/16384k)`-Bootloops
kamen von falscher **Flash-Size-Einstellung**: in der Arduino-IDE **Flash Size = 4 MB** wählen
(Board hat nur 4 MB), sonst Dauer-Reboot. Das ist eine IDE-Einstellung, kein Code.

---

## 5. Was funktioniert (Feature-Stand)

- Display-Ausgabe, Touch-Koordinaten (validiert), Betrieb ohne RTC per Dummy-Zeit.
- **WLAN:** Scan, scrollbare Netzwerkliste (5 sichtbar, Signalstärke, Schloss-Symbol),
  Verbindung mit Timeout, Credentials in `Preferences`, **NTP-Zeitsync**.
- **WLAN-Auto-Connect beim Boot** — mit kurzem Timeout, Board hängt nicht mehr,
  Fallback auf Dummy-Zeit wenn kein WLAN.
- **Passwort-Tastatur:** zwei Modi (ABC / 123+Symbole), **Shift** für Großbuchstaben,
  Sonderzeichen, visuelles Tasten-Feedback, Passwortanzeige (letzte Zeichen sichtbar),
  SHOW-Button (Passwort im Serial Monitor), DELETE/CLEAR.
- Wecker, Sonnenaufgang, Sunset/Abendlicht, Display-Zeitplan, Nachtlicht + Dimmen über Seitentaster.
- **WLAN-Statussymbol** oben rechts im Hauptscreen (grün = verbunden, grau + rotes X = getrennt) —
  im Code vorhanden; am Gerät zuletzt **nicht sichtbar** (siehe offene Aufgaben).

---

## 6. Offene Aufgaben

**Blocker zuerst (siehe Abschnitt 4):**
1. Toolchain festnageln (Core/GFX/bb_captouch-Versionen), LVGL entfernen → **kompilierbar machen**.
2. GT911-Touch-Init auf aktuelle API + korrekten Reset/INT-Pin (GPIO-227-Fehler beseitigen).
3. Flash Size in der IDE auf 4 MB.

**Darstellung:**
4. **Streifen im Himmel (Banding).** Ursache ist die geringe RGB565-Farbtiefe + `map()`-Stufen.
   Bisher versucht: Float-Interpolation, Zeilen-Dithering, Pixel-Dithering (Schachbrett) —
   laut Foto vom 23.02. **weiterhin sichtbar**. Nächste Ansätze: ordnungsbasiertes Bayer-Dithering
   (4×4-Matrix) oder gröberer, bewusst gestufter „Retro"-Verlauf statt feiner Verlauf.
5. **WLAN-Statussymbol wird am Gerät nicht angezeigt**, obwohl `drawWiFiIcon()` aufgerufen wird.
   Prüfen: wird es vom Himmel/`fillScreen` übermalt (Zeichenreihenfolge), stimmen die Koordinaten
   (x≈445, y≈5 bei 480×272), und wird `wifiConnected` korrekt gesetzt? (Debug-`Serial.printf` ist drin.)

**Smartphone-Optik (vom Nutzer gewünscht):**
6. Hauptscreen und Menüs insgesamt „smartphone-like" gestalten: größere Touch-Flächen,
   abgerundete Karten/Kacheln statt Textlisten, konsistente Farbpalette, sauberere Typo,
   klarer Header mit Status (Uhrzeit klein, WLAN, evtl. Wecker-Icon), sanfte Button-States.
   Die bestehende 3-Modus-Tastatur ist schon in diese Richtung gebaut — als Stilvorlage nehmen.

**Funktionen (nice to have):**
7. Automatische Sommer-/Winterzeit (POSIX-TZ `CET-1CEST,M3.5.0,M10.5.0/3`).
   Achtung: `setenv/tzset` hatte in einer früheren Session einen Boot-Hang verursacht —
   isoliert testen, nicht blockierend im `setup()`.
8. Großschreibung/weitere Sonderzeichen, `#+=`-dritter-Tastaturmodus (Platzhalter ist vorhanden).
9. WLAN trennen / gespeicherte Netze verwalten (löschen).

---

## 7. Konventionen / Hinweise für die Weiterarbeit

- **Sprache:** Code-Kommentare, Serial-Ausgaben und UI-Texte auf Deutsch.
- **Zeit immer über `getCurrentTime()`** holen, nie `rtc.now()` direkt (RTC ist optional).
- **Nur `gfx->*` (Arduino_GFX)** verwenden, keine `tft.*`-Aufrufe (das ist alter TFT_eSPI-Code).
- `color565(r,g,b)` statt `tft.color565(...)`.
- Vor jedem Vollbild-Neuzeichnen `gfx->fillScreen(TFT_BLACK)` — verhindert Geisterbilder
  (war Ursache des „Menu scheint durch"-Effekts).
- Credentials/Einstellungen liegen in `Preferences` und überleben Stromausfall; nur die Uhrzeit
  geht ohne RTC-Batterie verloren und wird per NTP neu geholt.
