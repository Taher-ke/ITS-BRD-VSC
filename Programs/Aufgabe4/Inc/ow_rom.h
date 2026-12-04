/**
 ******************************************************************************
 * @file    ow_rom.h
 * @author  Taher Keshavarzian
 * @date    27.11.2026
 * @brief   ROM-Befehle des 1-Wire-Busses: Read ROM, Match ROM, Skip ROM,
 *          Search ROM. Arbeitet mit dem 64-Bit Registration ROM:
 *
 *          Byte 0     : Family Code (0x10 = DS18S20, 0x28 = DS18B20)
 *          Byte 1 .. 6: 48-Bit Seriennummer
 *          Byte 7     : CRC ueber Byte 0 .. 6
 ******************************************************************************
 */
#ifndef OW_ROM_H
#define OW_ROM_H

#include <stdint.h>

#define OW_ROM_SIZE 8
#define OW_ROM_STR_SIZE 19 /**< "0x" + 16 Hex-Ziffern + '\0' */

/** 64-Bit Registration ROM, bytes[0] wird zuerst uebertragen (Family Code). */
typedef struct {
   uint8_t bytes[OW_ROM_SIZE];
} ow_rom_t;

/**
 * @brief  Read ROM (33h): ROM des einzigen Sensors am Bus lesen und pruefen.
 *         Nur fuer genau einen Sensor (Schritt 1). Bei mehreren Sensoren
 *         ueberlagern sich die Antworten (Wired-AND) -> CRC-Fehler.
 * @param  rom_p Ziel (Ausgabeparameter)
 * @return OW_OK oder Fehlercode
 */
int ow_read_rom(ow_rom_t *rom_p);

/**
 * @brief  Reset + Match ROM (55h) + 64 Bit: nur dieser Sensor bleibt aktiv.
 * @param  rom_p ROM des gewuenschten Sensors
 * @return OW_OK oder Fehlercode des Resets
 */
int ow_match_rom(const ow_rom_t *rom_p);

/**
 * @brief  Reset + Skip ROM (CCh): alle Sensoren sind angesprochen.
 * @return OW_OK oder Fehlercode des Resets
 */
int ow_skip_rom(void);

/**
 * @brief  Search ROM (F0h): findet die ROMs aller Sensoren am Bus.
 * @param  roms     Zielfeld mit max Eintraegen
 * @param  max      Groesse des Feldes
 * @param  count_p  Anzahl gefundener Sensoren (Ausgabeparameter)
 * @return OW_OK, OW_ERR_TOO_MANY (die ersten max sind gueltig) oder Fehler
 */
int ow_search_all(ow_rom_t roms[], int max, int *count_p);

/**
 * @brief  Family Code eines ROMs.
 */
uint8_t ow_rom_family(const ow_rom_t *rom_p);

/**
 * @brief Prueft CRC und schliesst ein ROM aus lauter 0-Bytes aus.
 * @return OW_OK, OW_ERR_CRC oder OW_ERR_ZERO_DATA
 */
int ow_rom_validate(const ow_rom_t *rom_p);

/**
 * @brief ROM als Hex-Zahl "0x" + Byte 7 .. Byte 0 (Family Code steht rechts).
 * @param rom_p ROM
 * @param str   Zielpuffer mit mind. OW_ROM_STR_SIZE Zeichen
 */
void ow_rom_to_string(const ow_rom_t *rom_p, char str[OW_ROM_STR_SIZE]);

#endif
// EOF
