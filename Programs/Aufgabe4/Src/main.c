/**
 ******************************************************************************
 * @file    main.c
 * @author  Taher Keshavarzian
 * @date    27.11.2026
 * @brief   GS Praktikumsaufgabe 4: Master eines 1-Wire-Busses mit
 *          Temperatursensoren DS18B20 / DS18S20.
 *
 *          Ablauf:
 *            1. Board, Timer, LCD und die Pins PD0/PD1 initialisieren
 *            2. Endlosschleife: ein Zyklus nach APP_STEP (ow_config.h)
 *               Schritt 3: Sensoren suchen -> Messung -> Werte anzeigen
 ******************************************************************************
 */

#include "init.h"
#include "ow_app.h"
#include "ow_hal.h"
#include "timing.h"

int main(void) {
   initITSboard(); // Takt 180 MHz, GPIO-Takte, LEDs
   timing_init();  // TIM2 fuer delay_us()
   ow_hal_init();  // PD0 Open-Drain (Bus), PD1 Push-Pull 1 (Versorgung)
   app_init();     // LCD, Titel, Tabellenkopf

   while (1) {
      app_cycle();
   }
}
// EOF
