/**
 ******************************************************************************
 * @file    ow_config.h
 * @author  Taher Keshavarzian
 * @date    27.11.2026
 * @brief   Zentrale Konfiguration fuer Aufgabe 4 (1-Wire-Bus).
 *          Alle Pins, Zeiten und Schalter stehen hier, nicht im Code verteilt.
 ******************************************************************************
 */
#ifndef OW_CONFIG_H
#define OW_CONFIG_H

/* ---------------- Schalter fuer die drei Schritte der Aufgabe ----------------
 * 1 = Basisfunktionen: genau ein Sensor, Read ROM, ROM + CRC anzeigen
 * 2 = Temperatur messen fuer bekannte ROMs (Konstanten in ow_app.c)
 * 3 = automatische Erkennung (Search ROM) + Temperatur messen  (Abgabe)
 */
#ifndef APP_STEP /* Host-Test kann den Schritt mit -D vorgeben */
#define APP_STEP 3
#endif

/* ---------------- Hardware (Abbildung 1 der Aufgabenstellung) ---------------- */
#define OW_PIN_DATA 0U  /**< PD0: 1-Wire-Bus (DQ), Open-Drain                */
#define OW_PIN_POWER 1U /**< PD1: immer 1 (Push-Pull), ueber 3,3 kOhm am Bus */

/* ---------------- Timer der ITS_BRD_LIB (TIM2, 90 MHz) ---------------- */
#define TICKS_PER_US 90U /**< 180 MHz Systemtakt, APB1-Timer 90 MHz */

/* ---------------- Anwendung ---------------- */
#define MAX_SENSORS 10        /**< so viele Zeilen hat die Tabelle auf dem LCD */
#define CONVERSION_TIME_MS 750U /**< tCONV max. bei 12 Bit (Datenblatt)         */
#define STEP1_PAUSE_MS 500U   /**< Pause zwischen zwei Lesevorgaengen (Schritt 1) */

/* Interrupts waehrend eines Zeitschlitzes sperren (Timing < 15 us sicher). */
#define OW_DISABLE_IRQ 1

/* DS18S20: 1 = erhoehte Aufloesung mit COUNT_REMAIN/COUNT_PER_C (Datenblatt S. 4),
 *          0 = einfache 0,5-Grad-Aufloesung (wie die Musteranzeige im Labor). */
#ifndef DS18S20_HIGH_RES
#define DS18S20_HIGH_RES 0
#endif

#endif
// EOF
