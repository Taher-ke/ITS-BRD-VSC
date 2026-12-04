/* Host-Test: simulierter 1-Wire-Bus mit Sensoren und virtueller Zeit */
#ifndef SIM_H
#define SIM_H
#include <stdbool.h>
#include <stdint.h>
#define SIM_MAX_DEV 16
void sim_clear(void);
int sim_add(const uint8_t rom[8], double temp); /* Index */
void sim_make_rom(uint8_t family, uint64_t serial, uint8_t rom[8]);
void sim_set_connected(int idx, bool on);
void sim_set_temp(int idx, double temp);
void sim_set_short(bool on);
void sim_set_resolution(int idx, int bits); /* nur DS18B20 */
extern int sim_timing_errors;
extern int sim_power_errors;
extern unsigned long long sim_now_us;
extern char sim_screen[25][41];
void sim_print_screen(void);
uint8_t sim_crc(const uint8_t *d, int len);
#endif
