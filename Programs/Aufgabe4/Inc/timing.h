/**
 ******************************************************************************
 * @file    timing.h
 * @author  Taher Keshavarzian
 * @date    27.11.2026
 * @brief   Aktives Warten in Mikro- und Millisekunden auf Basis des
 *          Timer-Moduls der ITS_BRD_LIB (wie in Aufgabe 2: getTimeStamp()).
 ******************************************************************************
 */
#ifndef TIMING_H
#define TIMING_H

#include <stdint.h>

/**
 * @brief Startet den 32-Bit-Timer (TIM2, 90 Ticks pro Mikrosekunde).
 */
void timing_init(void);

/**
 * @brief Wartet aktiv mindestens us Mikrosekunden.
 * @param us Wartezeit in Mikrosekunden (max. ca. 47 s)
 */
void delay_us(uint32_t us);

/**
 * @brief Wartet aktiv mindestens ms Millisekunden.
 * @param ms Wartezeit in Millisekunden
 */
void delay_ms(uint32_t ms);

#endif
// EOF
