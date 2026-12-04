/**
 ******************************************************************************
 * @file    onewire.h
 * @author  Taher Keshavarzian
 * @date    27.11.2026
 * @brief   1-Wire-Protokoll, Bit- und Byte-Ebene (Schritt 1: Basisfunktionen).
 *          Erzeugt Reset/Presence und die Zeitschlitze (Time Slots).
 *          Kennt keine Sensoren und keine ROM-Befehle.
 ******************************************************************************
 */
#ifndef ONEWIRE_H
#define ONEWIRE_H

#include <stdbool.h>
#include <stdint.h>

/**
 * @brief  Reset-Puls senden und auf den Presence-Puls warten.
 * @return OW_OK (mind. ein Sensor), OW_ERR_NO_PRESENCE oder OW_ERR_BUS_LOW
 */
int ow_reset(void);

/**
 * @brief Ein Bit in einem Write-Time-Slot senden.
 * @param bit true = Write 1, false = Write 0
 */
void ow_write_bit(bool bit);

/**
 * @brief  Ein Bit in einem Read-Time-Slot lesen.
 * @return true = 1, false = 0 (ein Sensor hat den Bus low gehalten)
 */
bool ow_read_bit(void);

/**
 * @brief Ein Byte senden, LSB zuerst.
 * @param byte zu sendendes Byte
 */
void ow_write_byte(uint8_t byte);

/**
 * @brief  Ein Byte lesen, LSB zuerst.
 * @return gelesenes Byte
 */
uint8_t ow_read_byte(void);

/**
 * @brief Mehrere Bytes hintereinander lesen.
 * @param buf_p Zielpuffer (mind. len Byte)
 * @param len   Anzahl der Bytes
 */
void ow_read_bytes(uint8_t *buf_p, int len);

/**
 * @brief Strong Pull-up fuer ms Millisekunden: beide Pins treiben 1.
 *        Muss spaetestens 10 us nach dem letzten Bit von Convert T beginnen.
 * @param ms Dauer in Millisekunden (Temperaturmessung: 750 ms)
 */
void ow_power_bus(uint32_t ms);

#endif
// EOF
