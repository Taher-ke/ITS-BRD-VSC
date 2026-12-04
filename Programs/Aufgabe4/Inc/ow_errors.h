/**
 ******************************************************************************
 * @file    ow_errors.h
 * @author  Taher Keshavarzian
 * @date    27.11.2026
 * @brief   Einheitliche Fehlercodes aller 1-Wire-Module.
 *          0 = kein Fehler, Fehler sind negativ (wie EOK/EOF in C).
 ******************************************************************************
 */
#ifndef OW_ERRORS_H
#define OW_ERRORS_H

#define OW_OK 0
#define OW_ERR_NO_PRESENCE (-1) /**< kein Sensor hat auf den Reset geantwortet  */
#define OW_ERR_BUS_LOW (-2)     /**< Bus ist vor dem Reset low (Kurzschluss)     */
#define OW_ERR_CRC (-3)         /**< CRC-Pruefsumme falsch                       */
#define OW_ERR_ZERO_DATA (-4)   /**< nur 0-Bytes gelesen (CRC waere sonst ok)    */
#define OW_ERR_SEARCH (-5)      /**< Search ROM: Bitpaar 1/1, niemand antwortet  */
#define OW_ERR_TOO_MANY (-6)    /**< mehr Sensoren am Bus als MAX_SENSORS        */
#define OW_ERR_FAMILY (-7)      /**< Family Code ist kein Temperatursensor       */

/**
 * @brief  Liefert einen kurzen Text zu einem Fehlercode (fuer das LCD).
 * @param  err Fehlercode (OW_OK oder OW_ERR_...)
 * @return Zeiger auf einen konstanten String
 */
const char *ow_error_text(int err);

#endif
// EOF
