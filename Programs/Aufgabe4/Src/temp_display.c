/**
 ******************************************************************************
 * @file    temp_display.c
 * @author  Taher Keshavarzian
 * @date    27.11.2026
 * @brief   Implementierung von temp_display.h (Text-Funktionen der ITS_BRD_LIB).
 ******************************************************************************
 */

#include "temp_display.h"
#include "LCD_GUI.h"
#include "ds18x20.h"
#include "lcd.h"
#include "ow_config.h"
#include "ow_errors.h"
#include <stdio.h>

#define LINE_WIDTH 40              /**< Zeichen pro Zeile, die ueberschrieben werden */
#define LINE_BUF_SIZE (LINE_WIDTH + 1)

#define ROW_TITLE 0
#define ROW_HEADER 2
#define ROW_FIRST_SENSOR 3
#define ROW_STATUS (ROW_FIRST_SENSOR + MAX_SENSORS + 1)

/** Text in Zeile row schreiben, rechts mit Leerzeichen auf LINE_WIDTH auffuellen. */
static void print_row(int row, const char *text) {
   char line[LINE_BUF_SIZE];
   (void)snprintf(line, sizeof(line), "%-*.*s", LINE_WIDTH, LINE_WIDTH, text);
   lcdGotoXY(0, row);
   lcdPrintS(line);
}

/** Sensorzeile: Typ, ROM und ein beliebiger Text in der letzten Spalte. */
static void print_sensor_row(int idx, const ow_rom_t *rom_p, const char *value) {
   char rom_str[OW_ROM_STR_SIZE];
   char line[LINE_BUF_SIZE];
   if ((idx < 0) || (idx >= MAX_SENSORS)) {
      return; // mehr Sensoren als Zeilen: nicht ueber die Statuszeile schreiben
   }
   ow_rom_to_string(rom_p, rom_str);
   (void)snprintf(line, sizeof(line), "%-7s %s %s", ds_family_name(ow_rom_family(rom_p)), rom_str, value);
   print_row(ROW_FIRST_SENSOR + idx, line);
}

void disp_init(const char *title) {
   GUI_init(DEFAULT_BRIGHTNESS);
   print_row(ROW_TITLE, title);
   print_row(ROW_HEADER, "Sensor  PDROM              Temp. [C]");
}

void disp_rom(int idx, const ow_rom_t *rom_p) {
   print_sensor_row(idx, rom_p, "CRC ok");
}

void disp_temperature(int idx, const ow_rom_t *rom_p, double temp) {
   char value[LINE_BUF_SIZE];
   (void)snprintf(value, sizeof(value), "%9.4f", temp);
   print_sensor_row(idx, rom_p, value);
}

void disp_sensor_error(int idx, const ow_rom_t *rom_p, int err) {
   print_sensor_row(idx, rom_p, ow_error_text(err));
}

void disp_clear_rows(int idx) {
   for (int i = idx; i < MAX_SENSORS; i++) {
      print_row(ROW_FIRST_SENSOR + i, "");
   }
}

void disp_status(unsigned int cycle, int count) {
   char line[LINE_BUF_SIZE];
   (void)snprintf(line, sizeof(line), "Zyklus %u: %d Sensor(en)", cycle, count);
   print_row(ROW_STATUS, line);
}

void disp_error(unsigned int cycle, int err) {
   char line[LINE_BUF_SIZE];
   (void)snprintf(line, sizeof(line), "Zyklus %u: FEHLER %s", cycle, ow_error_text(err));
   print_row(ROW_STATUS, line);
}
// EOF
