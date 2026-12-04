/**
 ******************************************************************************
 * @file    ow_app.h
 * @author  Taher Keshavarzian
 * @date    27.11.2026
 * @brief   Anwendung: ein Mess-/Lesezyklus je nach APP_STEP (ow_config.h).
 ******************************************************************************
 */
#ifndef OW_APP_H
#define OW_APP_H

/**
 * @brief Titel und Tabellenkopf fuer den gewaehlten Schritt ausgeben.
 */
void app_init(void);

/**
 * @brief Einen Zyklus ausfuehren (wird von main endlos aufgerufen).
 *        Fehler werden angezeigt; der naechste Zyklus versucht es erneut.
 */
void app_cycle(void);

#endif
// EOF
