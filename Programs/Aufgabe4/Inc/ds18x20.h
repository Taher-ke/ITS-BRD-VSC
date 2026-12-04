/**
 ******************************************************************************
 * @file    ds18x20.h
 * @author  Taher Keshavarzian
 * @date    27.11.2026
 * @brief   Temperatursensoren DS18B20 (Family 0x28) und DS18S20 (Family 0x10):
 *          Messung starten, Scratchpad lesen, Rohwert in Grad Celsius umrechnen.
 ******************************************************************************
 */
#ifndef DS18X20_H
#define DS18X20_H

#include "ow_rom.h"
#include <stdint.h>

#define FAMILY_DS18S20 0x10U
#define FAMILY_DS18B20 0x28U
#define DS_SCRATCHPAD_SIZE 9 /**< Byte 0..7 Daten, Byte 8 CRC */

/**
 * @brief  Startet die Messung in ALLEN Sensoren gleichzeitig
 *         (Skip ROM + Convert T) und versorgt sie 750 ms per Strong Pull-up.
 * @return OW_OK oder Fehlercode des Resets
 */
int ds_start_conversion_all(void);

/**
 * @brief  Liest das Scratchpad eines Sensors (Match ROM + Read Scratchpad),
 *         prueft die CRC und rechnet in Grad Celsius um.
 * @param  rom_p  ROM des Sensors
 * @param  temp_p Temperatur in Grad Celsius (Ausgabeparameter)
 * @return OW_OK oder Fehlercode
 */
int ds_read_temperature(const ow_rom_t *rom_p, double *temp_p);

/**
 * @brief  Rechnet ein gelesenes Scratchpad in Grad Celsius um.
 *         Getrennt von der Busfunktion, damit es auf dem PC testbar ist.
 * @param  family  Family Code des Sensors
 * @param  sp      Scratchpad (9 Byte, CRC schon geprueft)
 * @param  temp_p  Temperatur (Ausgabeparameter)
 * @return OW_OK oder OW_ERR_FAMILY
 */
int ds_scratchpad_to_celsius(uint8_t family, const uint8_t sp[DS_SCRATCHPAD_SIZE], double *temp_p);

/**
 * @brief  Name des Sensortyps zum Family Code ("DS18B20", "DS18S20", "??????").
 */
const char *ds_family_name(uint8_t family);

#endif
// EOF
