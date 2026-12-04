/* Host-Test: simulierter 1-Wire-Bus.
   Ersetzt ow_hal.c und timing.c. onewire.c laeuft UNVERAENDERT darauf.
   Die Sensoren reagieren auf Flanken mit virtueller Zeit und pruefen
   die Zeitbedingungen aus dem Datenblatt. */
#include "sim.h"
#include "ow_hal.h"
#include "timing.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

/* CRC berechnen (zum ERZEUGEN von Testdaten; geprueft wird mit checkCRC aus crc.c) */
uint8_t sim_crc(const uint8_t *d, int len) {
   uint8_t crc = 0;
   for (int i = 0; i < len; i++) {
      uint8_t b = d[i];
      for (int k = 0; k < 8; k++) {
         uint8_t mix = (uint8_t)((crc ^ b) & 1U);
         crc >>= 1;
         if (mix) crc ^= 0x8C;
         b >>= 1;
      }
   }
   return crc;
}

unsigned long long sim_now_us = 0;
int sim_timing_errors = 0;
int sim_power_errors = 0;
char sim_screen[25][41];

typedef struct {
   uint8_t rom[8];
   uint8_t sp[9];
   double temp;
   int res_bits;
   bool connected;
   bool active;
} dev_t;

static dev_t dev[SIM_MAX_DEV];
static int ndev = 0;
static bool bus_short = false;

enum { ST_IDLE, ST_ROM_CMD, ST_MATCH, ST_SEARCH, ST_FUNC, ST_TX };
static int state = ST_IDLE;
static int rx_byte = 0, rx_count = 0, pos = 0, phase = 0;
static int tx_len = 0, tx_idx = 0, tx_src = 0; /* 0 = ROM, 1 = Scratchpad */

static bool master_low = false;
static unsigned long long t_fall = 0, t_release = 0, t_presence = 0;
static int slot_tx = -1; /* -1 = Master schreibt, 0/1 = Sensor sendet */
static bool presence_pending = false;
static bool pullup_on = false;
static unsigned long long t_pullup_on = 0;
static bool convert_pending = false;
static unsigned long long t_convert_cmd = 0;

static void err(const char *msg) {
   sim_timing_errors++;
   printf("  TIMING: %s (t=%llu)\n", msg, sim_now_us);
}

static uint8_t dev_bit(const dev_t *d, int n) {
   const uint8_t *src = (0 == tx_src) ? d->rom : d->sp;
   return (uint8_t)((src[n / 8] >> (n % 8)) & 1U);
}

static void fill_scratchpad(dev_t *d, double t) {
   memset(d->sp, 0, 9);
   long raw;
   if (0x28 == d->rom[0]) {
      raw = lround(t * 16.0);
      int undef = 12 - d->res_bits;
      raw &= ~((1L << undef) - 1);
      d->sp[4] = (uint8_t)(0x1F | ((d->res_bits - 9) << 5));
      d->sp[5] = 0xFF;
      d->sp[6] = 0x0C;
      d->sp[7] = 0x10;
   } else {
      raw = lround(t * 2.0);
      d->sp[4] = 0xFF;
      d->sp[5] = 0xFF;
      d->sp[6] = 0x0C;
      d->sp[7] = 0x10;
   }
   d->sp[0] = (uint8_t)(raw & 0xFF);
   d->sp[1] = (uint8_t)((raw >> 8) & 0xFF);
   d->sp[2] = 0x4B;
   d->sp[3] = 0x46;
   d->sp[8] = sim_crc(d->sp, 8);
}

void sim_make_rom(uint8_t family, uint64_t serial, uint8_t rom[8]) {
   rom[0] = family;
   for (int i = 1; i < 7; i++) rom[i] = (uint8_t)(serial >> (8 * (i - 1)));
   rom[7] = sim_crc(rom, 7);
}

void sim_clear(void) {
   ndev = 0;
   bus_short = false;
   state = ST_IDLE;
   master_low = false;
   pullup_on = false;
   convert_pending = false;
}

int sim_add(const uint8_t rom[8], double temp) {
   dev_t *d = &dev[ndev];
   memcpy(d->rom, rom, 8);
   d->temp = temp;
   d->res_bits = 12;
   d->connected = true;
   fill_scratchpad(d, 85.0); /* Power-on-Wert */
   return ndev++;
}
void sim_set_connected(int idx, bool on) { dev[idx].connected = on; }
void sim_set_temp(int idx, double t) { dev[idx].temp = t; }
void sim_set_short(bool on) { bus_short = on; }
void sim_set_resolution(int idx, int bits) { dev[idx].res_bits = bits; }

static int active_count(void) {
   int n = 0;
   for (int i = 0; i < ndev; i++) n += dev[i].active ? 1 : 0;
   return n;
}

/* Bit, das die Sensoren im naechsten Slot senden (Wired-AND), -1 = keiner sendet */
static int slave_tx(void) {
   if (ST_TX != state && ST_SEARCH != state) return -1;
   if (ST_SEARCH == state && 2 == phase) return -1;
   if (0 == active_count()) return 1;
   int bus = 1;
   for (int i = 0; i < ndev; i++) {
      if (!dev[i].active) continue;
      int b;
      if (ST_TX == state) b = (tx_idx < tx_len) ? dev_bit(&dev[i], tx_idx) : 1;
      else { tx_src = 0; b = dev_bit(&dev[i], pos); if (1 == phase) b = !b; }
      bus &= b;
   }
   return bus;
}

static void after_tx(void) {
   if (ST_TX == state) { tx_idx++; if (tx_idx >= tx_len) state = ST_IDLE; }
   else phase++;
}

static void handle_byte(int b) {
   if (ST_ROM_CMD == state) {
      switch (b) {
      case 0x33: state = ST_TX; tx_src = 0; tx_len = 64; tx_idx = 0; break;
      case 0x55: state = ST_MATCH; pos = 0; break;
      case 0xCC: state = ST_FUNC; break;
      case 0xF0: state = ST_SEARCH; pos = 0; phase = 0; break;
      default: state = ST_IDLE;
      }
   } else { /* ST_FUNC */
      switch (b) {
      case 0x44: convert_pending = true; t_convert_cmd = sim_now_us; state = ST_IDLE; break;
      case 0xBE: state = ST_TX; tx_src = 1; tx_len = 72; tx_idx = 0; break;
      default: state = ST_IDLE;
      }
   }
}

static void slave_rx(int bit) {
   if (ST_ROM_CMD == state || ST_FUNC == state) {
      rx_byte |= bit << rx_count;
      if (8 == ++rx_count) { int b = rx_byte; rx_byte = 0; rx_count = 0; handle_byte(b); }
   } else if (ST_MATCH == state) {
      tx_src = 0;
      for (int i = 0; i < ndev; i++) if (dev[i].active && dev_bit(&dev[i], pos) != bit) dev[i].active = false;
      if (64 == ++pos) state = ST_FUNC;
   } else if (ST_SEARCH == state && 2 == phase) {
      tx_src = 0;
      for (int i = 0; i < ndev; i++) if (dev[i].active && dev_bit(&dev[i], pos) != bit) dev[i].active = false;
      phase = 0;
      if (64 == ++pos) state = ST_FUNC;
   }
}

static void slave_reset(void) {
   for (int i = 0; i < ndev; i++) dev[i].active = dev[i].connected;
   state = ST_ROM_CMD;
   rx_byte = 0; rx_count = 0;
   presence_pending = active_count() > 0;
   t_presence = sim_now_us;
}

/* ---------------- ow_hal.h ---------------- */
void ow_hal_init(void) { master_low = false; }

void ow_hal_drive_low(void) {
   if (master_low) return;
   if (pullup_on) err("drive_low waehrend Strong Pull-up");
   if (t_release != 0 && sim_now_us - t_release < 1) err("Recovery < 1 us");
   if (t_fall != 0 && !presence_pending && sim_now_us - t_fall < 60 && slot_tx != -2) err("Slot < 60 us");
   if (presence_pending && sim_now_us - t_presence < 480) err("Reset-Empfangszeit < 480 us");
   presence_pending = false;
   master_low = true;
   t_fall = sim_now_us;
   slot_tx = slave_tx();
}

void ow_hal_release(void) {
   if (!master_low) return;
   master_low = false;
   t_release = sim_now_us;
   unsigned long long d = t_release - t_fall;
   if (d >= 480) { slave_reset(); slot_tx = -2; return; }
   if (slot_tx >= 0) { /* Read-Slot */
      if (d < 1 || d > 13) err("Read: Low-Phase nicht 1..13 us");
      after_tx();
      return;
   }
   if (d > 120) err("Write: Low > 120 us");
   else if (d >= 15 && d < 60) err("Write: Low 15..60 us mehrdeutig");
   slave_rx(d < 15 ? 1 : 0);
}

bool ow_hal_read(void) {
   if (bus_short || master_low) return false;
   if (slot_tx == -2 && presence_pending) {
      unsigned long long d = sim_now_us - t_release;
      if (d < 480) {
         /* Sensor: wartet 15..60 us, low 60..240 us -> sicher low von 60 bis 75 us */
         if (d < 60 || d > 75) err("Presence ausserhalb 60..75 us abgetastet");
         return !(d >= 30 && d <= 150);
      }
   }
   if (slot_tx >= 0 && t_fall != 0) {
      unsigned long long d = sim_now_us - t_fall;
      if (d <= 60) {
         if (d > 15) err("Read: Abtastung nach mehr als 15 us");
         return 1 == slot_tx;
      }
   }
   return true;
}

void ow_hal_strong_pullup_on(void) {
   pullup_on = true;
   t_pullup_on = sim_now_us;
   if (convert_pending && sim_now_us - t_release > 10) { sim_power_errors++; printf("  POWER: Pull-up zu spaet\n"); }
}

void ow_hal_strong_pullup_off(void) {
   pullup_on = false;
   if (convert_pending) {
      if (sim_now_us - t_pullup_on >= 750000ULL) {
         for (int i = 0; i < ndev; i++) if (dev[i].active) fill_scratchpad(&dev[i], dev[i].temp);
      } else { sim_power_errors++; printf("  POWER: Pull-up zu kurz\n"); }
      convert_pending = false;
   }
}

/* ---------------- timing.h ---------------- */
void timing_init(void) {}
void delay_us(uint32_t us) { sim_now_us += us; }
void delay_ms(uint32_t ms) { sim_now_us += 1000ULL * ms; }

/* ---------------- LCD ---------------- */
static int cx = 0, cy = 0;
void GUI_init(int b) { (void)b; memset(sim_screen, ' ', sizeof(sim_screen)); for (int i = 0; i < 25; i++) sim_screen[i][40] = 0; }
void lcdGotoXY(int x, int y) { cx = x; cy = y; }
void lcdPrintS(const char *s) {
   while (*s && cx < 40 && cy < 25) sim_screen[cy][cx++] = *s++;
   if (*s) printf("  LCD: Zeile %d zu lang\n", cy);
}
void sim_print_screen(void) {
   printf("  +----------------------------------------+\n");
   for (int i = 0; i < 16; i++) printf("  |%s|\n", sim_screen[i]);
   printf("  +----------------------------------------+\n");
}
