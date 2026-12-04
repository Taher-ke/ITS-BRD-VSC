/**
 ******************************************************************************
 * @file    timing.c
 * @author  Taher Keshavarzian
 * @date    27.11.2026
 * @brief   Implementierung von timing.h.
 ******************************************************************************
 */

#include "timing.h"
#include "ow_config.h"
#include "timer.h"

#define US_PER_MS 1000U

void timing_init(void) {
   initTimer();
}

void delay_us(uint32_t us) {
   uint32_t start = getTimeStamp();
   uint32_t ticks = us * TICKS_PER_US;
   /* Unsigned-Differenz: funktioniert auch beim Ueberlauf des Zaehlers */
   while ((getTimeStamp() - start) < ticks) {
      /* aktiv warten */
   }
}

void delay_ms(uint32_t ms) {
   for (uint32_t i = 0; i < ms; i++) {
      delay_us(US_PER_MS);
   }
}
// EOF
