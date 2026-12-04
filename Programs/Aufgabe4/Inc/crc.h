/**
 ******************************************************************************
 * @file    crc.h
 * @author  Franz Korf, HAW Hamburg (crc.c); Header: Taher Keshavarzian
 * @date    27.11.2026
 * @brief   CRC-Pruefung des 1-Wire-Busses (vorgegebenes Modul crc.c).
 *          Polynom X^8 + X^5 + X^4 + 1 (Maxim Application Note 27).
 ******************************************************************************
 */
#ifndef CRC_H
#define CRC_H

#include <stdbool.h>

/**
 * @brief  Prueft Daten, deren letztes Byte die CRC ist.
 *         Die CRC ueber Daten + CRC-Byte ergibt genau dann 0, wenn alles stimmt.
 * @param  size Anzahl Byte inklusive CRC-Byte (ROM: 8, Scratchpad: 9)
 * @param  arr  Daten inklusive CRC-Byte am Ende
 * @return true, wenn die Pruefsumme stimmt
 */
bool checkCRC(unsigned int size, const unsigned char arr[size]);

#endif
// EOF
