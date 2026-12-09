/**
 ******************************************************************************
 * @file    ow_hal.c
 * @author  Taher Keshavarzian
 * @date    27.11.2026
 * @brief   Implementierung von ow_hal.h (direkter Registerzugriff, Kap. 4).
 ******************************************************************************
 */

#include "ow_hal.h"
#include "ow_config.h"
#include "stm32f4xx_hal.h"

#define OW_PORT GPIOD

/* Masken fuer die Register (2 Bit pro Pin in MODER und PUPDR) */
#define MODER_MASK(pin) (0x03U << (2U * (pin)))
#define MODER_OUTPUT(pin) (0x01U << (2U * (pin)))
#define PUPDR_MASK(pin) (0x03U << (2U * (pin)))
#define PIN_MASK(pin) (0x01U << (pin))

#define DATA_MASK PIN_MASK(OW_PIN_DATA)
#define POWER_MASK PIN_MASK(OW_PIN_POWER)

/* BSRR: untere 16 Bit setzen den Pin, obere 16 Bit setzen ihn zurueck.
   Ein einziger Schreibzugriff, kein Read-Modify-Write auf ODR noetig. */
#define BSRR_SET(mask) (mask)
#define BSRR_RESET(mask) ((mask) << 16U)

void ow_hal_init(void) {
   /* PD1: Push-Pull, Ausgang, dauerhaft 1 */
   OW_PORT->BSRR = BSRR_SET(POWER_MASK);
   OW_PORT->OTYPER &= ~POWER_MASK;
   OW_PORT->PUPDR &= ~PUPDR_MASK(OW_PIN_POWER);
   OW_PORT->MODER = (OW_PORT->MODER & ~MODER_MASK(OW_PIN_POWER)) | MODER_OUTPUT(OW_PIN_POWER);
   
   /* PD0: erst 1 ins ODR (= loslassen), dann Open-Drain, dann Ausgang.
      So entsteht beim Umschalten kein ungewollter Low-Puls auf dem Bus. */
   OW_PORT->BSRR = BSRR_SET(DATA_MASK);
   OW_PORT->OTYPER |= DATA_MASK;
   OW_PORT->PUPDR &= ~PUPDR_MASK(OW_PIN_DATA); // externer 3,3-kOhm-Widerstand reicht
   OW_PORT->MODER = (OW_PORT->MODER & ~MODER_MASK(OW_PIN_DATA)) | MODER_OUTPUT(OW_PIN_DATA);
}

void ow_hal_drive_low(void) {
   OW_PORT->BSRR = BSRR_RESET(DATA_MASK);
}

void ow_hal_release(void) {
   OW_PORT->BSRR = BSRR_SET(DATA_MASK);
}

bool ow_hal_read(void) {
   /* Der Eingangstreiber ist auch im Ausgangsmodus aktiv: IDR zeigt den
      echten Pegel auf der Leitung, auch wenn ein Sensor ihn auf 0 zieht. */
   return DATA_MASK == (OW_PORT->IDR & DATA_MASK);
}

void ow_hal_strong_pullup_on(void) {
   OW_PORT->BSRR = BSRR_SET(DATA_MASK); // ODR = 1
   OW_PORT->OTYPER &= ~DATA_MASK;       // Push-Pull: PD0 treibt aktiv 1
}

void ow_hal_strong_pullup_off(void) {
   OW_PORT->OTYPER |= DATA_MASK; // wieder Open-Drain, ODR = 1 -> losgelassen
}
// EOF
