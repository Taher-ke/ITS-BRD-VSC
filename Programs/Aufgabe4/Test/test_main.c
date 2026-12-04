/* Host-Test Aufgabe 4: echte Module (onewire, ow_rom, ds18x20, crc, ...)
   gegen den simulierten Bus aus mock/sim.c. */
#include "crc.h"
#include "ds18x20.h"
#include "onewire.h"
#include "ow_app.h"
#include "ow_errors.h"
#include "ow_rom.h"
#include "sim.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failed = 0, passed = 0;
#define EXPECT(cond, ...)                                                      \
   do {                                                                        \
      if (cond) { passed++; } else { failed++; printf("  FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } \
   } while (0)

#ifndef APP_ONLY
#define TESTS_USED
#endif
static const char *PHOTO[4] = {"0xb90008036384f210", "0xec00080363cb0a10", "0x8000080363a0e510", "0x7400080363808f10"};

static void rom_from_str(const char *s, ow_rom_t *r) {
   for (int i = 0; i < 8; i++) {
      unsigned v; sscanf(s + 2 + 2 * (7 - i), "%2x", &v); r->bytes[i] = (uint8_t)v;
   }
}

#ifdef TESTS_USED
static void test_crc(void) {
   printf("[1] CRC (AN27-Beispiel, ROMs aus dem Laborfoto)\n");
   uint8_t an27[8] = {0x02, 0x1C, 0xB8, 0x01, 0x00, 0x00, 0x00, 0xA2};
   EXPECT(0xA2 == sim_crc(an27, 7), "AN27 CRC = %02x", sim_crc(an27, 7));
   EXPECT(checkCRC(8, an27), "AN27 checkCRC");
   an27[3] ^= 0x04;
   EXPECT(!checkCRC(8, an27), "1-Bit-Fehler erkannt");
   /* checkCRC (crc.c des Professors) gegen unabhaengige Referenz */
   int diff = 0;
   srand(1);
   for (int k = 0; k < 200000; k++) {
      uint8_t d[9]; int n = 2 + rand() % 8;
      for (int i = 0; i < n; i++) d[i] = (uint8_t)rand();
      if (rand() & 1) d[n - 1] = sim_crc(d, n - 1);
      diff += (checkCRC((unsigned)n, d) != (0 == sim_crc(d, n)));
   }
   EXPECT(0 == diff, "checkCRC == Referenz (%d Abweichungen)", diff);
   for (int i = 0; i < 4; i++) {
      ow_rom_t r; char s[OW_ROM_STR_SIZE];
      rom_from_str(PHOTO[i], &r);
      ow_rom_to_string(&r, s);
      EXPECT(0 == strcmp(s, PHOTO[i]), "to_string %s", s);
      EXPECT(OW_OK == ow_rom_validate(&r), "Foto-ROM %s CRC", PHOTO[i]);
      EXPECT(0x10 == ow_rom_family(&r), "Family");
   }
   ow_rom_t z; memset(&z, 0, sizeof z);
   EXPECT(OW_ERR_ZERO_DATA == ow_rom_validate(&z), "0-ROM erkannt");
}

static void test_convert(void) {
   printf("[2] Umrechnung (Tabellen der Datenblaetter)\n");
   struct { uint8_t fam; uint16_t raw; double t; } tab[] = {
      {0x28, 0x07D0, 125.0}, {0x28, 0x0550, 85.0}, {0x28, 0x0191, 25.0625}, {0x28, 0x00A2, 10.125},
      {0x28, 0x0008, 0.5}, {0x28, 0x0000, 0.0}, {0x28, 0xFFF8, -0.5}, {0x28, 0xFF5E, -10.125},
      {0x28, 0xFE6F, -25.0625}, {0x28, 0xFC90, -55.0},
      {0x10, 0x00AA, 85.0}, {0x10, 0x0032, 25.0}, {0x10, 0x0001, 0.5}, {0x10, 0x0000, 0.0},
      {0x10, 0xFFFF, -0.5}, {0x10, 0xFFCE, -25.0}, {0x10, 0xFF92, -55.0}};
   for (size_t i = 0; i < sizeof tab / sizeof tab[0]; i++) {
      uint8_t sp[9] = {(uint8_t)tab[i].raw, (uint8_t)(tab[i].raw >> 8), 0, 0, 0x7F, 0xFF, 0x0C, 0x10, 0};
      double t = 999;
      int e = ds_scratchpad_to_celsius(tab[i].fam, sp, &t);
      EXPECT(OW_OK == e && fabs(t - tab[i].t) < 1e-9, "%02x %04x -> %f (soll %f)", tab[i].fam, tab[i].raw, t, tab[i].t);
   }
   /* DS18B20 mit 9 Bit: unterste 3 Bit undefiniert -> werden ignoriert */
   uint8_t sp9[9] = {0x97, 0x01, 0, 0, 0x1F, 0xFF, 0x0C, 0x10, 0};
   double t; ds_scratchpad_to_celsius(0x28, sp9, &t);
   EXPECT(fabs(t - 25.0) < 1e-9, "9 Bit: %f", t);
   uint8_t sp[9] = {0};
   EXPECT(OW_ERR_FAMILY == ds_scratchpad_to_celsius(0x22, sp, &t), "fremde Family");
}

static void test_reset(void) {
   printf("[3] Reset / Presence\n");
   sim_clear();
   EXPECT(OW_ERR_NO_PRESENCE == ow_reset(), "leerer Bus");
   uint8_t rom[8]; sim_make_rom(0x28, 0x123456, rom); sim_add(rom, 21.0);
   EXPECT(OW_OK == ow_reset(), "ein Sensor");
   EXPECT(OW_OK == ow_reset(), "zweimal hintereinander");
   sim_set_short(true);
   EXPECT(OW_ERR_BUS_LOW == ow_reset(), "Kurzschluss");
   sim_set_short(false);
}

static void test_read_rom(void) {
   printf("[4] Read ROM (Schritt 1)\n");
   sim_clear();
   ow_rom_t r;
   EXPECT(OW_ERR_NO_PRESENCE == ow_read_rom(&r), "kein Sensor");
   ow_rom_t p; rom_from_str(PHOTO[0], &p); sim_add(p.bytes, 20.5);
   EXPECT(OW_OK == ow_read_rom(&r) && 0 == memcmp(&r, &p, 8), "ein Sensor");
   ow_rom_t q; rom_from_str(PHOTO[1], &q); sim_add(q.bytes, 20.0);
   int e = ow_read_rom(&r);
   EXPECT(OW_OK != e, "zwei Sensoren -> Kollision erkannt (%s)", ow_error_text(e));
}

static int find(const ow_rom_t *roms, int n, const uint8_t *rom) {
   int hits = 0;
   for (int i = 0; i < n; i++) hits += (0 == memcmp(roms[i].bytes, rom, 8));
   return hits;
}

static void test_search(void) {
   printf("[5] Search ROM\n");
   ow_rom_t roms[10]; int n = -1;
   sim_clear();
   EXPECT(OW_ERR_NO_PRESENCE == ow_search_all(roms, 10, &n) && 0 == n, "leerer Bus");

   /* die 4 Sensoren aus dem Laborfoto */
   uint8_t all[4][8];
   for (int i = 0; i < 4; i++) { ow_rom_t r; rom_from_str(PHOTO[i], &r); memcpy(all[i], r.bytes, 8); sim_add(r.bytes, 20.0); }
   EXPECT(OW_OK == ow_search_all(roms, 10, &n) && 4 == n, "4 Sensoren, n=%d", n);
   for (int i = 0; i < 4; i++) EXPECT(1 == find(roms, n, all[i]), "Foto-ROM %d genau einmal", i);

   /* ROMs, die sich nur im letzten Seriennummer-Bit bzw. im Family Code unterscheiden */
   sim_clear();
   uint8_t a[8], b[8], c[8];
   sim_make_rom(0x28, 0x100, a); sim_make_rom(0x28, 0x101, b); sim_make_rom(0x10, 0x100, c);
   sim_add(a, 1); sim_add(b, 2); sim_add(c, 3);
   EXPECT(OW_OK == ow_search_all(roms, 10, &n) && 3 == n && find(roms, n, a) && find(roms, n, b) && find(roms, n, c), "aehnliche ROMs");

   /* Zufall: 300 Busse mit 1..10 Sensoren */
   srand(4711);
   int bad = 0;
   for (int k = 0; k < 300; k++) {
      sim_clear();
      int cnt = 1 + rand() % 10;
      uint8_t rs[10][8];
      for (int i = 0; i < cnt; i++) {
         uint64_t ser = ((uint64_t)rand() << 16) ^ (uint64_t)rand();
         if (rand() % 3 == 0 && i > 0) ser = (uint64_t)rs[i - 1][1] ^ (1ULL << (rand() % 48)); /* nah beieinander */
         sim_make_rom((rand() & 1) ? 0x28 : 0x10, ser, rs[i]);
         int dup = 0; for (int j = 0; j < i; j++) dup |= !memcmp(rs[i], rs[j], 8);
         if (dup) { i--; continue; }
         sim_add(rs[i], 20);
      }
      int e = ow_search_all(roms, 10, &n);
      int ok = (OW_OK == e) && (n == cnt);
      for (int i = 0; ok && i < cnt; i++) ok = (1 == find(roms, n, rs[i]));
      bad += !ok;
   }
   EXPECT(0 == bad, "Zufallsbusse: %d falsch", bad);

   /* 11 Sensoren, Platz fuer 10 */
   sim_clear();
   for (int i = 0; i < 11; i++) { uint8_t r[8]; sim_make_rom(0x28, 1000 + 7 * i, r); sim_add(r, 20); }
   EXPECT(OW_ERR_TOO_MANY == ow_search_all(roms, 10, &n) && 10 == n, "zu viele: n=%d", n);
}

static void test_measure(void) {
   printf("[6] Messung (Convert T + Strong Pull-up + Read Scratchpad)\n");
   sim_clear();
   uint8_t a[8], b[8], c[8];
   sim_make_rom(0x28, 0xABCDEF, a); sim_make_rom(0x10, 0x123456, b); sim_make_rom(0x28, 0x777, c);
   int ia = sim_add(a, 23.4375); sim_add(b, -12.5); int ic = sim_add(c, 0.0);
   sim_set_resolution(ic, 10);
   sim_set_temp(ic, 30.3);
   double t;
   ow_rom_t ra, rb, rc; memcpy(ra.bytes, a, 8); memcpy(rb.bytes, b, 8); memcpy(rc.bytes, c, 8);
   EXPECT(OW_OK == ds_read_temperature(&ra, &t) && fabs(t - 85.0) < 1e-9, "vor der Messung: Power-on 85 C (%f)", t);
   unsigned long long t0 = sim_now_us;
   EXPECT(OW_OK == ds_start_conversion_all(), "Convert T");
   EXPECT(sim_now_us - t0 >= 750000, "mind. 750 ms Pull-up");
   EXPECT(OW_OK == ds_read_temperature(&ra, &t) && fabs(t - 23.4375) < 1e-9, "DS18B20 %f", t);
   EXPECT(OW_OK == ds_read_temperature(&rb, &t) && fabs(t + 12.5) < 1e-9, "DS18S20 %f", t);
   EXPECT(OW_OK == ds_read_temperature(&rc, &t) && fabs(t - 30.25) < 1e-9, "DS18B20 10 Bit %f", t);
   sim_set_connected(ia, false);
   int e = ds_read_temperature(&ra, &t);
   EXPECT(OW_ERR_CRC == e, "abgesteckter Sensor -> %s", ow_error_text(e));
   EXPECT(0 == sim_power_errors, "Strong Pull-up rechtzeitig und lang genug");
}

#endif

static void test_app(void) {
   printf("[7] Anwendung Schritt %d: zwei Zyklen, Sensor ab- und angesteckt\n", APP_STEP);
   sim_clear();
   uint8_t rom[8];
   int idx[4];
   for (int i = 0; i < 4; i++) { ow_rom_t r; rom_from_str(PHOTO[i], &r); idx[i] = sim_add(r.bytes, 20.0 + 0.5 * (i % 2 ? 0 : 1)); }
   sim_make_rom(0x28, 0xC0FFEE, rom); int ib = sim_add(rom, -3.0625);
   (void)ib;
   if (1 == APP_STEP) { for (int i = 1; i < 4; i++) sim_set_connected(idx[i], false); sim_set_connected(ib, false); }
   app_init();
   app_cycle();
   sim_print_screen();
   sim_set_connected(idx[1], false);
   app_cycle();
   sim_print_screen();
   if (1 == APP_STEP) { sim_set_connected(idx[0], false); app_cycle(); sim_print_screen(); }
}

int main(void) {
#ifndef APP_ONLY
   test_crc();
   test_convert();
   test_reset();
   test_read_rom();
   test_search();
   test_measure();
#endif
   test_app();
   EXPECT(0 == sim_timing_errors, "Zeitbedingungen des Datenblatts eingehalten (%d Verletzungen)", sim_timing_errors);
   printf("\n%d bestanden, %d fehlgeschlagen, virtuelle Zeit %.3f s\n", passed, failed, (double)sim_now_us / 1e6);
   return failed ? 1 : 0;
}
