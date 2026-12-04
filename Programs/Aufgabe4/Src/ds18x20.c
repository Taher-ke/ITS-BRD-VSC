/**
 ******************************************************************************
 * @file    ds18x20.c
 * @author  Taher Keshavarzian
 * @date    27.11.2026
 * @brief   Implementierung von ds18x20.h.
 *
 *          Scratchpad (beide Typen):
 *            Byte 0/1 Temperatur LSB/MSB, Byte 2/3 TH/TL (Alarm),
 *            Byte 8 CRC
 *          DS18B20: Byte 4 = Konfiguration (Aufloesung R1 R0), 1 Digit = 1/16 C
 *          DS18S20: Byte 6 = COUNT_REMAIN, Byte 7 = COUNT_PER_C, 1 Digit = 1/2 C
 ******************************************************************************
 */

#include "ds18x20.h"
#include "crc.h"
#include "onewire.h"
#include "ow_config.h"
#include "ow_errors.h"
#include <stdbool.h>

/* Funktionsbefehle (Datenblatt, "Function Commands") */
#define CMD_CONVERT_T 0x44U
#define CMD_READ_SCRATCHPAD 0xBEU

/* Positionen im Scratchpad */
#define SP_TEMP_LSB 0
#define SP_TEMP_MSB 1
#define SP_CONFIG 4
#define SP_COUNT_REMAIN 6
#define SP_COUNT_PER_C 7

#define B20_DIGITS_PER_DEGREE 16.0 /**< 12 Bit: 0,0625 C pro Digit */
#define S20_DIGITS_PER_DEGREE 2.0  /**< 9 Bit: 0,5 C pro Digit     */
#define S20_QUARTER_DEGREE 0.25    /**< Korrektur bei erhoehter Aufloesung */

/* DS18B20 Konfigurationsregister: Bit 6..5 = R1 R0 (00 = 9 Bit ... 11 = 12 Bit) */
#define B20_RES_SHIFT 5U
#define B20_RES_MASK 0x03U
#define B20_MAX_RES_CODE 3U

#define BITS_PER_BYTE 8U
#define SIGN_LIMIT 0x8000L /**< ab hier ist der 16-Bit-Wert negativ */
#define WORD_RANGE 0x10000L

/** Zwei Bytes zu einer vorzeichenbehafteten 16-Bit-Zahl (Zweierkomplement). */
static long to_signed16(uint16_t raw) {
   long value = (long)raw;
   if (value >= SIGN_LIMIT) {
      value -= WORD_RANGE;
   }
   return value;
}

int ds_start_conversion_all(void) {
   int err = ow_skip_rom(); // alle Sensoren gleichzeitig ansprechen
   if (OW_OK != err) {
      return err;
   }
   ow_write_byte(CMD_CONVERT_T);
   /* Sofort (< 10 us) Strong Pull-up: parasitaer versorgte Sensoren brauchen
      waehrend der Wandlung bis zu 1,5 mA. Der Bus ist so lange blockiert. */
   ow_power_bus(CONVERSION_TIME_MS);
   return OW_OK;
}

int ds_read_temperature(const ow_rom_t *rom_p, double *temp_p) {
   uint8_t sp[DS_SCRATCHPAD_SIZE];

   int err = ow_match_rom(rom_p); // nur dieser Sensor antwortet
   if (OW_OK != err) {
      return err;
   }
   ow_write_byte(CMD_READ_SCRATCHPAD);
   ow_read_bytes(sp, DS_SCRATCHPAD_SIZE);

   /* Antwortet der Sensor nicht, liest der Master lauter 1-Bits (0xFF):
      deren CRC stimmt nicht. Lauter 0-Bytes haetten CRC 0 -> extra pruefen. */
   bool all_zero = true;
   for (int i = 0; i < DS_SCRATCHPAD_SIZE; i++) {
      if (0U != sp[i]) {
         all_zero = false;
      }
   }
   if (all_zero) {
      return OW_ERR_ZERO_DATA;
   }
   if (!checkCRC((unsigned int)DS_SCRATCHPAD_SIZE, sp)) {
      return OW_ERR_CRC;
   }
   return ds_scratchpad_to_celsius(ow_rom_family(rom_p), sp, temp_p);
}

int ds_scratchpad_to_celsius(uint8_t family, const uint8_t sp[DS_SCRATCHPAD_SIZE], double *temp_p) {
   uint16_t raw = (uint16_t)(((unsigned int)sp[SP_TEMP_MSB] << BITS_PER_BYTE) | (unsigned int)sp[SP_TEMP_LSB]);

   if (FAMILY_DS18B20 == family) {
      /* Bei weniger als 12 Bit sind die untersten Bits undefiniert: loeschen */
      unsigned int res_code = ((unsigned int)sp[SP_CONFIG] >> B20_RES_SHIFT) & B20_RES_MASK;
      unsigned int undefined_bits = B20_MAX_RES_CODE - res_code;
      raw &= (uint16_t)~((1U << undefined_bits) - 1U);
      *temp_p = (double)to_signed16(raw) / B20_DIGITS_PER_DEGREE;
      return OW_OK;
   }

   if (FAMILY_DS18S20 == family) {
#if DS18S20_HIGH_RES
      /* Datenblatt DS18S20 "Operation": 0,5-Bit abschneiden, dann
         T = TEMP_READ - 0,25 + (COUNT_PER_C - COUNT_REMAIN) / COUNT_PER_C */
      double count_per_c = (double)sp[SP_COUNT_PER_C];
      if (0.0 < count_per_c) {
         double temp_read = (double)to_signed16((uint16_t)(raw & 0xFFFEU)) / S20_DIGITS_PER_DEGREE;
         *temp_p = temp_read - S20_QUARTER_DEGREE + ((count_per_c - (double)sp[SP_COUNT_REMAIN]) / count_per_c);
         return OW_OK;
      }
#endif
      *temp_p = (double)to_signed16(raw) / S20_DIGITS_PER_DEGREE;
      return OW_OK;
   }

   return OW_ERR_FAMILY;
}

const char *ds_family_name(uint8_t family) {
   if (FAMILY_DS18B20 == family) {
      return "DS18B20";
   }
   if (FAMILY_DS18S20 == family) {
      return "DS18S20";
   }
   return "??????";
}
// EOF
