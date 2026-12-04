 /*
  *******************************************************************
  * @file crc.c
	*
  * @author Franz Korf, HAW Hamburg
  * @date April 2016
  * @brief Dieses Modul implementiert den CRC check.
  *
  * Angepasst (Taher Keshavarzian, 27.11.2026), Algorithmus unveraendert:
  *  - Schleifenzaehler unsigned (vorher Warnung -Wsign-compare:
  *    int byteCount < unsigned int size)
  *  - Konstanten mit U-Suffix bzw. als #define (clang-tidy:
  *    hicpp-signed-bitwise, readability-magic-numbers)
  * Gegen die Originalfassung mit 2 Mio. Zufallsdaten getestet: identisch.
  *******************************************************************
  */

#include "crc.h"

#define BITS_PER_BYTE 8U
#define STAGE_0_SHIFT 7U  /**< Rueckkopplung wird zur neuen ersten Stufe (Bit 7) */
#define STAGE_5_SHIFT 3U  /**< Stufe 5 (X^4-Abgriff) liegt auf Bit 3          */
#define STAGE_6_SHIFT 2U  /**< Stufe 6 (X^5-Abgriff) liegt auf Bit 2          */
#define STAGE_0_MASK (0x01U << STAGE_0_SHIFT)
#define STAGE_5_MASK (0x01U << STAGE_5_SHIFT)
#define STAGE_6_MASK (0x01U << STAGE_6_SHIFT)

bool checkCRC(const unsigned int size, const unsigned char arr[size]){
   unsigned char crc = 0x00U;
   for (unsigned int byteCount = 0U; byteCount < size; byteCount ++) {
      unsigned int currentByte = arr[byteCount]; // leftmost bit : first stage, rightmost bit : 8TH stage
      for (unsigned int bitCount = 0U ; bitCount < BITS_PER_BYTE ; bitCount ++) {
         unsigned int intputXorStage8 = (currentByte ^ (unsigned int)crc) & 0x01U;
         unsigned int newStage0 = (intputXorStage8 << STAGE_0_SHIFT);
         unsigned int newStage5 = ((intputXorStage8 << STAGE_5_SHIFT) ^ ((unsigned int)crc >> 1U)) & STAGE_5_MASK;
         unsigned int newStage6 = ((intputXorStage8 << STAGE_6_SHIFT) ^ ((unsigned int)crc >> 1U)) & STAGE_6_MASK;
         unsigned int shifted = ((unsigned int)crc >> 1U) & ~(STAGE_6_MASK | STAGE_5_MASK | STAGE_0_MASK);
         crc = (unsigned char)(shifted | newStage0 | newStage5 | newStage6);
         currentByte = currentByte >> 1U;
      }
   }
	return 0x00U == crc;
}
// EOF
