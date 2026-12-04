/**
 ******************************************************************************
 * @file    ow_errors.c
 * @author  Taher Keshavarzian
 * @date    27.11.2026
 * @brief   Implementierung von ow_errors.h.
 ******************************************************************************
 */

#include "ow_errors.h"

const char *ow_error_text(int err) {
   switch (err) {
   case OW_OK:
      return "ok";
   case OW_ERR_NO_PRESENCE:
      return "Kein Sensor am Bus";
   case OW_ERR_BUS_LOW:
      return "Bus dauerhaft low";
   case OW_ERR_CRC:
      return "CRC-Fehler";
   case OW_ERR_ZERO_DATA:
      return "Nur 0-Bytes gelesen";
   case OW_ERR_SEARCH:
      return "Search ROM abgebrochen";
   case OW_ERR_TOO_MANY:
      return "Zu viele Sensoren";
   case OW_ERR_FAMILY:
      return "Unbekannter Family Code";
   default:
      return "Unbekannter Fehler";
   }
}
// EOF
