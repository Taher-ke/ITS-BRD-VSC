/**
 ******************************************************************************
 * @file    ow_rom.c
 * @author  Taher Keshavarzian
 * @date    27.11.2026
 * @brief   Implementierung von ow_rom.h.
 ******************************************************************************
 */

#include "ow_rom.h"
#include "crc.h"
#include "onewire.h"
#include "ow_errors.h"
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

/* ROM-Befehle (Datenblatt, "ROM Commands") */
#define CMD_READ_ROM 0x33U
#define CMD_MATCH_ROM 0x55U
#define CMD_SKIP_ROM 0xCCU
#define CMD_SEARCH_ROM 0xF0U

#define ROM_BITS (OW_ROM_SIZE * 8)
#define BITS_PER_BYTE 8
#define FAMILY_INDEX 0

/* ---------------- Hilfsfunktionen fuer einzelne ROM-Bits ---------------- */

/** Bit Nummer n (0 = LSB von Byte 0) aus dem ROM lesen. */
static bool get_rom_bit(const ow_rom_t *rom_p, int n) {
   return 0U != (rom_p->bytes[n / BITS_PER_BYTE] & (0x01U << (unsigned int)(n % BITS_PER_BYTE)));
}

/** Bit Nummer n im ROM setzen oder loeschen. */
static void set_rom_bit(ow_rom_t *rom_p, int n, bool value) {
   uint8_t mask = (uint8_t)(0x01U << (unsigned int)(n % BITS_PER_BYTE));
   if (value) {
      rom_p->bytes[n / BITS_PER_BYTE] |= mask;
   } else {
      rom_p->bytes[n / BITS_PER_BYTE] &= (uint8_t)~mask;
   }
}

/* ---------------- oeffentliche Funktionen ---------------- */

uint8_t ow_rom_family(const ow_rom_t *rom_p) {
   return rom_p->bytes[FAMILY_INDEX];
}

int ow_rom_validate(const ow_rom_t *rom_p) {
   /* 8 x 0x00 hat die CRC 0 und wuerde die Pruefung bestehen
      (z. B. Bus waehrend des Lesens kurzgeschlossen). */
   bool all_zero = true;
   for (int i = 0; i < OW_ROM_SIZE; i++) {
      if (0U != rom_p->bytes[i]) {
         all_zero = false;
      }
   }
   if (all_zero) {
      return OW_ERR_ZERO_DATA;
   }
   return checkCRC((unsigned int)OW_ROM_SIZE, rom_p->bytes) ? OW_OK : OW_ERR_CRC;
}

int ow_read_rom(ow_rom_t *rom_p) {
   int err = ow_reset();
   if (OW_OK != err) {
      return err;
   }
   ow_write_byte(CMD_READ_ROM);
   ow_read_bytes(rom_p->bytes, OW_ROM_SIZE);
   return ow_rom_validate(rom_p);
}

int ow_match_rom(const ow_rom_t *rom_p) {
   int err = ow_reset();
   if (OW_OK != err) {
      return err;
   }
   ow_write_byte(CMD_MATCH_ROM);
   for (int i = 0; i < OW_ROM_SIZE; i++) {
      ow_write_byte(rom_p->bytes[i]);
   }
   return OW_OK;
}

int ow_skip_rom(void) {
   int err = ow_reset();
   if (OW_OK != err) {
      return err;
   }
   ow_write_byte(CMD_SKIP_ROM);
   return OW_OK;
}

/**
 * @brief  Ein Durchlauf von Search ROM: findet genau ein ROM.
 *
 *         Pro Bitposition antworten alle noch aktiven Sensoren zweimal:
 *         erst mit ihrem Bit, dann mit dem invertierten Bit (Wired-AND):
 *           0 1 -> alle aktiven haben 0      1 0 -> alle aktiven haben 1
 *           0 0 -> Konflikt (Diskrepanz)     1 1 -> kein Sensor antwortet
 *         Der Master schreibt danach die gewaehlte Richtung; Sensoren mit
 *         dem anderen Bit schalten sich bis zum naechsten Reset ab.
 *
 * @param  rom_p              ROM des vorigen Durchlaufs, danach das neue ROM
 * @param  last_discrepancy_p Position (1..64) der Diskrepanz, bei der im
 *                            vorigen Durchlauf 0 gewaehlt wurde; 0 = keine
 * @return OW_OK oder Fehlercode
 */
static int search_next(ow_rom_t *rom_p, int *last_discrepancy_p) {
   int err = ow_reset();
   if (OW_OK != err) {
      return err;
   }
   ow_write_byte(CMD_SEARCH_ROM);

   int last_zero = 0; // letzte Diskrepanz in diesem Durchlauf mit Wahl 0
   for (int pos = 1; pos <= ROM_BITS; pos++) {
      bool id_bit = ow_read_bit();
      bool cmp_bit = ow_read_bit();
      bool direction = false;

      if (id_bit && cmp_bit) {
         return OW_ERR_SEARCH; // kein Sensor hat geantwortet
      }
      if (id_bit != cmp_bit) {
         direction = id_bit; // alle aktiven Sensoren haben dasselbe Bit
      } else {
         /* Diskrepanz: Sensoren mit 0 UND mit 1 an dieser Stelle */
         if (pos < *last_discrepancy_p) {
            direction = get_rom_bit(rom_p, pos - 1); // Weg vom letzten Mal folgen
         } else {
            direction = (pos == *last_discrepancy_p); // diesmal den 1-Zweig nehmen
         }
         if (!direction) {
            last_zero = pos; // hier gibt es noch einen unbesuchten 1-Zweig
         }
      }
      set_rom_bit(rom_p, pos - 1, direction);
      ow_write_bit(direction);
   }
   *last_discrepancy_p = last_zero;
   return ow_rom_validate(rom_p);
}

int ow_search_all(ow_rom_t roms[], int max, int *count_p) {
   ow_rom_t rom;
   int last_discrepancy = 0;
   *count_p = 0;
   (void)memset(&rom, 0, sizeof(rom));

   do {
      if (*count_p >= max) {
         return OW_ERR_TOO_MANY; // es gibt noch unbesuchte Zweige
      }
      int err = search_next(&rom, &last_discrepancy);
      if (OW_OK != err) {
         return err;
      }
      roms[*count_p] = rom;
      (*count_p)++;
   } while (0 != last_discrepancy); // 0: alle Zweige besucht -> fertig

   return OW_OK;
}

void ow_rom_to_string(const ow_rom_t *rom_p, char str[OW_ROM_STR_SIZE]) {
   int pos = snprintf(str, OW_ROM_STR_SIZE, "0x");
   for (int i = OW_ROM_SIZE - 1; i >= 0; i--) {
      pos += snprintf(&str[pos], (size_t)(OW_ROM_STR_SIZE - pos), "%02x", rom_p->bytes[i]);
   }
}
// EOF
