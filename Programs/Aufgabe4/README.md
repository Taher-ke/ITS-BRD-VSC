# GS Praktikumsaufgabe 4 – 1-Wire-Bus

Team: Taher Keshavarzian (Matrikel-Nr. ____), ________ (Matrikel-Nr. ____)

Das ITS-Board ist Master eines 1-Wire-Busses an PD0. Es findet alle Temperatursensoren (DS18B20, Family Code 0x28, und DS18S20, Family Code 0x10) automatisch, startet zyklisch eine Messung und zeigt Typ, 64-Bit-ROM und Temperatur auf dem LCD an.

## 1. Modulkonzept

Schichten von unten (Hardware) nach oben (Anwendung). Jede Schicht benutzt nur die Schicht direkt darunter.

```
main ──> ow_app ───────────────> temp_display ──> LCD (ITS_BRD_LIB)
            │                         │
            ├──> ds18x20  (Sensor)    └──> ow_errors (Fehlertexte)
            │       │
            └──> ow_rom   (ROM-Befehle: Read/Match/Skip/Search ROM) ──> crc (vorgegeben)
                    │
                 onewire  (Reset/Presence, Bit- und Byte-Zeitschlitze)
                    │
            ┌───────┴────────┐
         ow_hal (PD0/PD1)   timing (delay_us/delay_ms) ──> timer (ITS_BRD_LIB, TIM2)
```

| Modul | Aufgabe | Schnittstelle |
|---|---|---|
| `ow_config.h` | Pins, Timer-Takt, Messzeit, Schalter `APP_STEP` (1/2/3) | – |
| `ow_errors` | einheitliche Fehlercodes (0 = ok, < 0 = Fehler), Texte fürs LCD | `ow_error_text()` |
| `timing` | aktives Warten mit dem Timer aus Aufgabe 2 (90 Ticks/µs) | `timing_init()`, `delay_us()`, `delay_ms()` |
| `ow_hal` | einziger Zugriff auf GPIO-Register: PD0 Open-Drain, PD1 Push-Pull 1, Strong Pull-up | `ow_hal_init()`, `ow_hal_drive_low()`, `ow_hal_release()`, `ow_hal_read()`, `ow_hal_strong_pullup_on/off()` |
| `onewire` | Schritt 1: Reset/Presence, Write-1/Write-0/Read-Slots, Bytes (LSB zuerst), Bus-Versorgung | `ow_reset()`, `ow_write_bit()`, `ow_read_bit()`, `ow_write_byte()`, `ow_read_byte()`, `ow_read_bytes()`, `ow_power_bus()` |
| `crc` | vorgegebenes Modul von Prof. Korf: CRC nach AN27 (X⁸+X⁵+X⁴+1). Algorithmus unverändert, nur Zähler unsigned und Konstanten benannt (sonst `-Wsign-compare` bzw. clang-tidy-Warnungen); per Vergleichstest identisch zum Original | `checkCRC()` |
| `ow_rom` | 64-Bit-ROM: Read ROM, Match ROM, Skip ROM, Search ROM, Prüfung, Textausgabe | `ow_read_rom()`, `ow_match_rom()`, `ow_skip_rom()`, `ow_search_all()`, `ow_rom_validate()`, `ow_rom_to_string()` |
| `ds18x20` | Convert T mit Strong Pull-up, Read Scratchpad, Umrechnung je Family Code | `ds_start_conversion_all()`, `ds_read_temperature()`, `ds_scratchpad_to_celsius()`, `ds_family_name()` |
| `temp_display` | einzige LCD-Ausgabe: Tabelle, Statuszeile, Fehler | `disp_init()`, `disp_rom()`, `disp_temperature()`, `disp_sensor_error()`, `disp_clear_rows()`, `disp_status()`, `disp_error()` |
| `ow_app` | ein Zyklus je Schritt 1/2/3 | `app_init()`, `app_cycle()` |
| `main` | Initialisierung, Endlosschleife | – |

Wiederverwendbarkeit: `onewire`, `ow_rom` und `crc` kennen keine Temperatursensoren und funktionieren mit jedem 1-Wire-Baustein. Ein anderer Pin bedeutet nur eine Änderung in `ow_config.h`.

## 2. Hardware

- PD1: Push-Pull, dauerhaft 1. Versorgt den Bus über 3,3 kΩ (Pull-up-Widerstand).
- PD0: Open-Drain. ODR = 0 zieht den Bus auf GND, ODR = 1 lässt los (hochohmig), der Widerstand zieht auf 1. Der Pegel wird über IDR gelesen.
- Sensoren parasitär versorgt (VDD an GND). Während der Messung (Convert T) braucht ein Sensor bis 1,5 mA. Über 3,3 kΩ reicht das nicht, deshalb schaltet PD0 für 750 ms auf Push-Pull 1: **beide Pins treiben 1** (Strong Pull-up). Kein anderer Busverkehr in dieser Zeit.

## 3. Zeiten (µs)

| Signal | Master | Bedingung im Datenblatt |
|---|---|---|
| Reset | 480 low, 70 warten, Presence lesen, 410 warten | Reset ≥ 480; Sensor wartet 15–60, dann 60–240 low |
| Write 1 | 6 low, 64 high | innerhalb von 15 loslassen, Slot ≥ 60 |
| Write 0 | 60 low, 10 high | 60–120 low, Recovery ≥ 1 |
| Read | 6 low, 9 loslassen, lesen, 55 warten | Daten nur 15 nach der fallenden Flanke gültig |
| Strong Pull-up | sofort nach Convert T, 750 ms | spätestens 10 nach dem Befehl, tCONV = 750 ms |

Während eines Zeitschlitzes sind Interrupts gesperrt (`OW_DISABLE_IRQ`), damit z. B. der SysTick das 15-µs-Fenster nicht verlängert.

## 4. Ablauf eines Zyklus (Schritt 3)

1. Search ROM (F0h) so oft, bis alle ROMs gefunden sind; jedes ROM per CRC geprüft.
2. Reset, Skip ROM (CCh), Convert T (44h), 750 ms Strong Pull-up: alle Sensoren messen gleichzeitig.
3. Für jeden Sensor: Reset, Match ROM (55h) + 64 Bit, Read Scratchpad (BEh), 9 Byte lesen, CRC prüfen, umrechnen.
4. Anzeige; Zeilen von abgesteckten Sensoren werden gelöscht.

Schritt 1 (`APP_STEP 1`): Read ROM (33h) eines einzelnen Sensors, ROM und CRC-Ergebnis anzeigen, alle 0,5 s wiederholen.
Schritt 2 (`APP_STEP 2`): wie Schritt 3, aber mit festen ROMs in `ow_app.c` statt Search ROM.

## 5. Fehlerbehandlung

| Fehler | Code | Reaktion |
|---|---|---|
| kein Presence-Puls | `OW_ERR_NO_PRESENCE` | Meldung, nächster Zyklus versucht es erneut |
| Bus vor dem Reset low (Kurzschluss/fehlender Widerstand) | `OW_ERR_BUS_LOW` | Meldung |
| CRC von ROM oder Scratchpad falsch | `OW_ERR_CRC` | betroffene Zeile zeigt „CRC-Fehler“ |
| nur 0-Bytes gelesen (CRC wäre zufällig 0) | `OW_ERR_ZERO_DATA` | Meldung |
| Search ROM: Bitpaar 1/1 | `OW_ERR_SEARCH` | Meldung |
| mehr als `MAX_SENSORS` Sensoren | `OW_ERR_TOO_MANY` | die ersten 10 werden angezeigt, Meldung |
| unbekannter Family Code | `OW_ERR_FAMILY` | Zeile zeigt Fehler |

## 6. Tests

Host-Test (`sh Test/run_host_test.sh`): Die eigenen Module laufen unverändert auf dem PC. `Test/mock/sim.c` ersetzt nur `ow_hal` und `timing` durch einen simulierten Bus mit virtueller Zeit. Die simulierten Sensoren reagieren auf die Flanken des Masters und prüfen jede Zeitbedingung des Datenblatts.

| Test | Erwartung | Ergebnis |
|---|---|---|
| CRC Beispiel AN27 (02 1C B8 01 00 00 00) | A2h | ✓ |
| `checkCRC` gegen unabhängige Referenz (200 000 Zufallsdaten) und gegen Originalfassung (2 Mio.) | identisch | ✓ |
| 4 ROMs vom Laborfoto | CRC korrekt, Anzeige gleich | ✓ |
| Umrechnung: alle Tabellenwerte DS18B20 / DS18S20 | exakt | ✓ |
| DS18B20 mit 9/10 Bit Auflösung | undefinierte Bits ignoriert | ✓ |
| leerer Bus / Kurzschluss | NO_PRESENCE / BUS_LOW | ✓ |
| Read ROM mit 1 / 2 Sensoren | ROM korrekt / Fehler erkannt | ✓ |
| Search ROM: 4 Laborsensoren, ähnliche ROMs, 300 Zufallsbusse mit 1–10 Sensoren | jedes ROM genau einmal | ✓ |
| 11 Sensoren | TOO_MANY, 10 angezeigt | ✓ |
| Messung vor Convert T | 85 °C (Power-on-Wert) | ✓ |
| Convert T | Strong Pull-up ≤ 10 µs danach, ≥ 750 ms | ✓ |
| abgesteckter Sensor | CRC-Fehler nur in seiner Zeile | ✓ |
| Zeitbedingungen (alle Slots) | 0 Verletzungen | ✓ |
| Gegenprobe: Write-1 20 µs, Read-Abtastung 14+6 µs, Presence 40 µs | Simulation meldet Verletzung | ✓ |

Tests auf dem ITS-Board (im Labor ausfüllen):

| Test | Erwartung | Ergebnis |
|---|---|---|
| Schritt 1, ein Sensor | ROM, „CRC ok“ | |
| Schritt 1, kein Sensor | „Kein Sensor am Bus“ | |
| Schritt 3, alle Sensoren | alle ROMs, ca. 20 °C | |
| Sensor mit Kältespray / warmem Löffel | Temperatur fällt / steigt | |
| Sensor während des Betriebs abziehen / anstecken | Zeile verschwindet / erscheint | |
| Oszilloskop an PD0 | Reset 480 µs, Slots ca. 70 µs, 750 ms high | |

clang-tidy: keine Warnungen (geprüft mit bugprone, cert, clang-analyzer, misc, readability, performance, hicpp-signed-bitwise).

## 7. Projekt (Aufgabe_4.cproject.yml)

Gruppe `Program/User/Src`: `main.c`, `timing.c`, `ow_hal.c`, `onewire.c`, `crc.c`, `ow_rom.c`, `ds18x20.c`, `temp_display.c`, `ow_errors.c`, `ow_app.c`. Kein USB nötig, Systemtakt bleibt 180 MHz.
