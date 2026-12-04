/**
 ******************************************************************************
 * @file    temp_display.h
 * @author  Taher Keshavarzian
 * @date    27.11.2026
 * @brief   Einzige Stelle mit LCD-Ausgabe. Tabelle "Sensor | PDROM | Temp."
 *          mit einer Zeile pro Sensor und einer Statuszeile unten.
 *          Zeilen werden ueberschrieben statt geloescht (kein Flackern).
 ******************************************************************************
 */
#ifndef TEMP_DISPLAY_H
#define TEMP_DISPLAY_H

#include "ow_rom.h"

/**
 * @brief Display initialisieren, Titel und Tabellenkopf ausgeben.
 * @param title Titelzeile (z. B. "Schritt 3: automatische Erkennung")
 */
void disp_init(const char *title);

/**
 * @brief Zeile idx: Sensortyp und ROM, ohne Temperatur (Schritt 1).
 */
void disp_rom(int idx, const ow_rom_t *rom_p);

/**
 * @brief Zeile idx: Sensortyp, ROM und Temperatur.
 */
void disp_temperature(int idx, const ow_rom_t *rom_p, double temp);

/**
 * @brief Zeile idx: Sensortyp, ROM und Fehlertext statt Temperatur.
 */
void disp_sensor_error(int idx, const ow_rom_t *rom_p, int err);

/**
 * @brief Loescht die Sensorzeilen ab idx (z. B. Sensor wurde abgesteckt).
 */
void disp_clear_rows(int idx);

/**
 * @brief Statuszeile: Zykluszaehler und Anzahl Sensoren.
 */
void disp_status(unsigned int cycle, int count);

/**
 * @brief Statuszeile: Fehlermeldung des Zyklus.
 */
void disp_error(unsigned int cycle, int err);

#endif
// EOF
