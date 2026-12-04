/**
 ******************************************************************************
 * @file    onewire.c
 * @author  Taher Keshavarzian
 * @date    27.11.2026
 * @brief   Implementierung von onewire.h.
 *
 *          Zeiten in Mikrosekunden nach den Datenblaettern DS18B20/DS18S20
 *          (Abschnitt "1-Wire Signaling") und den Standardwerten von Maxim:
 *
 *          Reset:    480 low | 70 loslassen, dann Presence lesen | 410 warten
 *          Write 1:    6 low | 64 high                      (Slot 70 us)
 *          Write 0:   60 low | 10 high (Recovery)           (Slot 70 us)
 *          Read:       6 low |  9 loslassen, dann lesen | 55 warten
 *
 *          Bedingungen aus dem Datenblatt:
 *          - Slot mind. 60 us, zwischen zwei Slots mind. 1 us Recovery
 *          - Write 1: Bus innerhalb von 15 us loslassen
 *          - Read: Bit ist nur 15 us nach der fallenden Flanke gueltig
 *            -> Abtastung nach 6 + 9 = 15 us, so spaet wie moeglich
 ******************************************************************************
 */

#include "onewire.h"
#include "ow_config.h"
#include "ow_errors.h"
#include "ow_hal.h"
#include "stm32f4xx_hal.h"
#include "timing.h"

#define T_RESET_LOW_US 480U
#define T_PRESENCE_WAIT_US 70U
#define T_RESET_REST_US 410U

#define T_WRITE1_LOW_US 6U
#define T_WRITE1_HIGH_US 64U
#define T_WRITE0_LOW_US 60U
#define T_WRITE0_HIGH_US 10U

#define T_READ_LOW_US 6U
#define T_READ_SAMPLE_US 9U
#define T_READ_REST_US 55U

#define BITS_PER_BYTE 8
#define MSB_MASK 0x80U

/* Waehrend eines Zeitschlitzes darf kein Interrupt (z. B. SysTick) die
   Zeiten verlaengern: Write 1 und Read haben nur ein 15-us-Fenster. */
#if OW_DISABLE_IRQ
#define ENTER_CRITICAL() __disable_irq()
#define LEAVE_CRITICAL() __enable_irq()
#else
#define ENTER_CRITICAL()
#define LEAVE_CRITICAL()
#endif

int ow_reset(void) {
   /* Im Ruhezustand muss der Bus high sein. Ist er low, ist er kurzgeschlossen
      oder der Widerstand fehlt; ein "Presence" waere dann nur vorgetaeuscht. */
   if (!ow_hal_read()) {
      return OW_ERR_BUS_LOW;
   }

   ow_hal_drive_low();
   delay_us(T_RESET_LOW_US); // Reset-Puls: mind. 480 us low

   ENTER_CRITICAL();
   ow_hal_release();
   delay_us(T_PRESENCE_WAIT_US); // Sensor wartet 15-60 us, zieht dann 60-240 us low
   bool presence = !ow_hal_read(); // low = mindestens ein Sensor antwortet
   LEAVE_CRITICAL();

   delay_us(T_RESET_REST_US); // Rest der 480 us Empfangszeit abwarten
   return presence ? OW_OK : OW_ERR_NO_PRESENCE;
}

void ow_write_bit(bool bit) {
   ENTER_CRITICAL();
   ow_hal_drive_low();
   if (bit) {
      delay_us(T_WRITE1_LOW_US); // kurz low: Sensor tastet ab 15 us ab -> sieht 1
      ow_hal_release();
      delay_us(T_WRITE1_HIGH_US);
   } else {
      delay_us(T_WRITE0_LOW_US); // ganzen Slot low: Sensor sieht 0
      ow_hal_release();
      delay_us(T_WRITE0_HIGH_US); // Recovery
   }
   LEAVE_CRITICAL();
}

bool ow_read_bit(void) {
   ENTER_CRITICAL();
   ow_hal_drive_low();
   delay_us(T_READ_LOW_US); // Slot starten (mind. 1 us low)
   ow_hal_release();
   delay_us(T_READ_SAMPLE_US);
   bool bit = ow_hal_read(); // Sensor haelt low (0) oder laesst los (1)
   LEAVE_CRITICAL();
   delay_us(T_READ_REST_US); // Slot zu Ende, Sensor laesst spaetestens jetzt los
   return bit;
}

void ow_write_byte(uint8_t byte) {
   for (int i = 0; i < BITS_PER_BYTE; i++) {
      ow_write_bit(0U != (byte & 0x01U)); // LSB zuerst
      byte >>= 1U;
   }
}

uint8_t ow_read_byte(void) {
   uint8_t byte = 0;
   for (int i = 0; i < BITS_PER_BYTE; i++) {
      byte >>= 1U;
      if (ow_read_bit()) {
         byte |= MSB_MASK; // erstes Bit wandert bis ganz nach rechts (LSB)
      }
   }
   return byte;
}

void ow_read_bytes(uint8_t *buf_p, int len) {
   for (int i = 0; i < len; i++) {
      buf_p[i] = ow_read_byte();
   }
}

void ow_power_bus(uint32_t ms) {
   ow_hal_strong_pullup_on(); // PD0 und PD1 treiben 1
   delay_ms(ms);
   ow_hal_strong_pullup_off();
}
// EOF
