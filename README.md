# WordClock for BTZ

Das Projekt basiert auf dem WordClock-Quellcode von **Kater--S**. Vielen Dank für die sehr gute Grundlage, auf der wir aufbauen konnten. Aus dieser Basis ist eine Uhr entstanden, die als stilvolles Detail in Büroräumen hängt. Der Schwerpunkt der Arbeit lag darauf, die Uhr unabhängig vom Netzwerk zu machen: Die aktuelle Version nutzt ein RTC-Modul und kann die Uhrzeit lokal per Tasten einstellen.

<p align="center">
  <img src="Dokumentation/Bilder/2026-04-01_aktueller-Stand-der-Hardware.jpg" alt="Aktueller Hardwarestand" height="420">
</p>

## Überblick

Die Uhr zeigt die Zeit als Satz in einer beleuchteten Buchstabenmatrix an:

<p align="center">
  <img src="Dokumentation/Bilder/Wort-Matrix_Folie.jpg" alt="Wortmatrix-Folie" height="320">
</p>

Zusätzlich unterstützt die Firmware konfigurierbare Farben, Tag-/Nacht-Helligkeit und zeitgesteuerte Ereignisanzeigen wie Kaffee-, Essens- oder Trinkpausen.

## Aktueller Stand

- Firmware: `Code/WordClock_V0.1.3_btz`
- Controller: LOLIN/Wemos D1 mini auf ESP8266-Basis
- Zeitsignal: DS3231-RTC-Modul über I2C
- Anzeige: WS2812-LED-Matrix mit 13x13 Feldern
- Bedienung: zwei Taster zum lokalen Einstellen der Uhrzeit

<p align="center">
  <img src="Dokumentation/Bilder/Controller_on.jpg" alt="Controller im Betrieb" height="320">
</p>

## Projektstruktur

```text
Code/                       Firmware für den Mikrocontroller
Dokumentation/              Schaltbilder, Fotos und Zusatzdokumentation
Dokumentation/Bilder/       Fotos des aktuellen Aufbaus
3D_Printer/                 STL-Dateien für das LED-Raster
Plotter/                    Layout für die Wortmaske
Druck/                      Kurzanleitung für die Zeiteinstellung
Material/                   Materialliste und Bestell-/Referenzbilder
Anleitung Wortuhr.pdf       kompakte technische Anleitung
```

## Hardware

Die Uhr wird in Schichten zusammengebaut:

1. Glasplatte mit schwarzer Plotterfolie und ausgeschnittenen Buchstaben
2. Diffusorfolie für gleichmäßiges Licht
3. 3D-gedrucktes 13x13-Raster gegen Lichtüberlauf
4. WS2812-LED-Streifen, serpentinisch verlegt
5. Trägerplatte 
6. separat: Controller, RTC-Modul, Stromversorgung und Tastern

## Firmware

Die aktuelle Firmware liegt unter:

```text
Code/WordClock_V0.1.3_btz/
```

Zentrale Konfigurationen befinden sich in `config.h`:

- Pinbelegung für LED-Streifen, RTC und Buttons
- Betriebsmodus `RTC_MODE` oder `NTP_MODE`
- Grundfarbe und Highlight-Farbe
- Tag-/Nacht-Helligkeit
- Ereignisse zu festen Uhrzeiten

Die Uhr wurde auf den RTC-Betrieb optimiert.

```cpp
#define GET_TIME_MODE RTC_MODE
```

Damit benötigt die Uhr im Normalbetrieb kein WLAN und ist in der aktuellen Version auch nicht hinreichend im WLAN-Modus getestet. Die Zeit wird aus dem DS3231-Modul gelesen.

## Uhrzeit einstellen

Die Uhr besitzt zwei Taster:

- Button A: Einstellmodus starten und Werte erhöhen
- Button B: Eingabe bestätigen und zum nächsten Schritt wechseln

Kurzablauf:

1. Button A lange drücken, um den Einstellmodus zu starten.
2. Stunden mit Button A einstellen.
3. Mit Button B zu den Minuten wechseln.
4. Minuten mit Button A einstellen.
5. Mit Button B speichern.

Die genaue Bedienung ist in `Anleitung Wortuhr.pdf` und in der Kurzanleitung unter `Druck/` beschrieben.

## Firmware flashen

Die Firmware wird mit der Arduino IDE auf das Board geladen.

Benötigte Arduino-Libraries:

- `Adafruit NeoPixel`
- `RTClib`
- `ezTime`
- `WiFiManager`

## Dokumentation

- `Anleitung Wortuhr.pdf` für Aufbau, Bedienung, Events, Farben und typische Stolperstellen
- `Dokumentation/` für Schaltbilder und Fotos
- `Material/` für Materialliste und Referenzbilder
- `3D_Printer/` für das gedruckte Raster
- `Plotter/` für die Wortmatrix-Folie
