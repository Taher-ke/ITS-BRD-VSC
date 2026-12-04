/**
 ******************************************************************************
 * @file    ow_hal.h
 * @author  Taher Keshavarzian
 * @date    27.11.2026
 * @brief   Pin-Ebene des 1-Wire-Busses (Hardware Abstraction Layer).
 *          Nur dieses Modul greift auf die GPIO-Register von Port D zu.
 *
 *          PD0 = Bus (DQ), Open-Drain: 0 -> Bus aktiv low, 1 -> loslassen.
 *          PD1 = immer 1 im Push-Pull-Mode, versorgt den Bus ueber 3,3 kOhm.
 ******************************************************************************
 */
#ifndef OW_HAL_H
#define OW_HAL_H

#include <stdbool.h>

/**
 * @brief Konfiguriert PD0 (Open-Drain, losgelassen) und PD1 (Push-Pull, 1).
 */
void ow_hal_init(void);

/**
 * @brief Zieht den Bus aktiv auf 0 (PD0 schaltet nach GND durch).
 */
void ow_hal_drive_low(void);

/**
 * @brief Laesst den Bus los: PD0 hochohmig, der Widerstand zieht auf 1.
 */
void ow_hal_release(void);

/**
 * @brief Liest den aktuellen Pegel des Busses.
 * @return true = high, false = low
 */
bool ow_hal_read(void);

/**
 * @brief Strong Pull-up ein: PD0 treibt im Push-Pull-Mode eine 1.
 *        Damit treiben beide Pins eine 1 (Strom fuer die Temperaturmessung).
 */
void ow_hal_strong_pullup_on(void);

/**
 * @brief Strong Pull-up aus: PD0 wieder Open-Drain (losgelassen).
 */
void ow_hal_strong_pullup_off(void);

#endif
// EOF
