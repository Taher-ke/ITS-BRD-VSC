/**
 ******************************************************************************
 * @file    ow_app.c
 * @author  Taher Keshavarzian
 * @date    27.11.2026
 * @brief   Implementierung von ow_app.h.
 *
 *          Schritt 1: Read ROM eines einzelnen Sensors, CRC pruefen, anzeigen
 *          Schritt 2: bekannte ROMs (Konstanten): Messung starten, Werte lesen
 *          Schritt 3: Search ROM findet alle Sensoren, dann wie Schritt 2
 ******************************************************************************
 */

#include "ow_app.h"
#include "ds18x20.h"
#include "ow_config.h"
#include "ow_errors.h"
#include "ow_rom.h"
#include "temp_display.h"
#include "timing.h"

static unsigned int cycle = 0; /**< Zykluszaehler: zeigt, dass das Programm laeuft */

#if (2 == APP_STEP)
/* ROMs der Sensoren im Labor, ermittelt mit Schritt 1.
   Byte 0 = Family Code ... Byte 7 = CRC (Anzeige liest sich von rechts nach links:
   0xb90008036384f210 -> {0x10, 0xf2, 0x84, 0x63, 0x03, 0x08, 0x00, 0xb9}).
   Fuer das eigene Board mit den Werten aus Schritt 1 ersetzen! */
static const ow_rom_t KNOWN_ROMS[] = {
   {{0x10, 0xf2, 0x84, 0x63, 0x03, 0x08, 0x00, 0xb9}},
   {{0x10, 0x0a, 0xcb, 0x63, 0x03, 0x08, 0x00, 0xec}},
   {{0x10, 0xe5, 0xa0, 0x63, 0x03, 0x08, 0x00, 0x80}},
   {{0x10, 0x8f, 0x80, 0x63, 0x03, 0x08, 0x00, 0x74}},
};
#define NUM_KNOWN_ROMS ((int)(sizeof(KNOWN_ROMS) / sizeof(KNOWN_ROMS[0])))
#endif

#if (1 != APP_STEP)
/**
 * @brief Messung in allen Sensoren starten, danach jeden Sensor einzeln lesen.
 * @param roms  ROMs der Sensoren
 * @param count Anzahl
 */
static void measure_and_show(const ow_rom_t roms[], int count) {
   int err = ds_start_conversion_all();
   if (OW_OK != err) {
      disp_clear_rows(0);
      disp_error(cycle, err);
      return;
   }
   for (int i = 0; i < count; i++) {
      double temp = 0.0;
      err = ds_read_temperature(&roms[i], &temp);
      if (OW_OK == err) {
         disp_temperature(i, &roms[i], temp);
      } else {
         disp_sensor_error(i, &roms[i], err); // nur dieser Sensor ist betroffen
      }
   }
   disp_clear_rows(count); // Zeilen frueherer, jetzt fehlender Sensoren
   disp_status(cycle, count);
}
#endif

void app_init(void) {
#if (1 == APP_STEP)
   disp_init("1-Wire Schritt 1: Read ROM");
#elif (2 == APP_STEP)
   disp_init("1-Wire Schritt 2: bekannte Sensoren");
#else
   disp_init("1-Wire Schritt 3: automatische Erkennung");
#endif
}

void app_cycle(void) {
   cycle++;

#if (1 == APP_STEP)
   ow_rom_t rom;
   int err = ow_read_rom(&rom);
   if (OW_OK == err) {
      disp_rom(0, &rom);
      disp_status(cycle, 1);
   } else {
      disp_clear_rows(0);
      disp_error(cycle, err); // z. B. "Kein Sensor am Bus"
   }
   delay_ms(STEP1_PAUSE_MS);

#elif (2 == APP_STEP)
   measure_and_show(KNOWN_ROMS, NUM_KNOWN_ROMS);

#else
   /* static: 10 x 8 Byte nicht bei jedem Aufruf auf den Stack legen */
   static ow_rom_t roms[MAX_SENSORS];
   int count = 0;
   int err = ow_search_all(roms, MAX_SENSORS, &count);
   if ((OW_OK != err) && (OW_ERR_TOO_MANY != err)) {
      disp_clear_rows(0);
      disp_error(cycle, err);
      return;
   }
   measure_and_show(roms, count);
   if (OW_ERR_TOO_MANY == err) {
      disp_error(cycle, err); // die ersten MAX_SENSORS werden trotzdem angezeigt
   }
#endif
}
// EOF
