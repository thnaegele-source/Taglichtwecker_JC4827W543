# Taglichtwecker_JC4827W543

Sonnenaufgangs-/Sonnenuntergangs-Wecker auf dem Guition JC4827W543 (ESP32-S3, 480×272, GT911-Touch)
mit WS2812-LED-Streifen.

- Sketch: `Taglichtwecker_JC4827W543.ino` (Arduino IDE; der Ordner muss `Taglichtwecker_JC4827W543` heißen)
- Board: ESP32-S3, Flash Size **4 MB**
- Bibliotheken: GFX Library for Arduino, TouchLib, Adafruit NeoPixel, RTClib
- Hardware, Stand und offene Aufgaben: [CLAUDE.md](CLAUDE.md)
- `referenz/tft_espi_alt/`: alter TFT_eSPI-Code, nur als Vorlage

## Vorschau am PC

`tools/sim/run.sh` (braucht g++ und Python mit Pillow) bedient den Sketch simuliert und legt Bilder in `tools/sim/build/` ab.

## Fremde Inhalte

- Schrift [Inter](https://rsms.me/inter/), SIL Open Font License 1.1 (`tools/OFL-Inter.txt`)
- Symbole [Material Symbols](https://fonts.google.com/icons), Apache License 2.0
- Hintergrundfoto [Canazei Granite Ridges](https://unsplash.com/photos/yrwpJwDNSHE) (Dolomiten) von Benjamin Voros, CC0
- Wetterdaten zur Laufzeit von [Open-Meteo](https://open-meteo.com/), CC BY 4.0, kostenlos für nicht kommerzielle Nutzung
