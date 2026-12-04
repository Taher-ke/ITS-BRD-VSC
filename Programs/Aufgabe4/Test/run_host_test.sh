#!/bin/sh
# Host-Test (PC, ohne ITS-Board). Uebersetzt die eigenen Module UNVERAENDERT
# zusammen mit einem simulierten 1-Wire-Bus (Test/mock/sim.c ersetzt
# ow_hal.c und timing.c) und prueft Protokoll, Zeiten, CRC, Search ROM.
# Aufruf aus dem Projektordner:  sh Test/run_host_test.sh
S=Src
for STEP in 3 2 1; do
  EXTRA=""; [ "$STEP" != 3 ] && EXTRA="-DAPP_ONLY"
  gcc -std=c11 -Wall -Wextra -fsanitize=address,undefined -DAPP_STEP=$STEP $EXTRA \
      -ITest/mock -IInc -o Test/owtest Test/test_main.c Test/mock/sim.c \
      $S/onewire.c $S/ow_rom.c $S/crc.c $S/ds18x20.c $S/ow_errors.c \
      $S/temp_display.c $S/ow_app.c -lm || exit 1
  echo "===== APP_STEP=$STEP ====="
  ./Test/owtest || exit 1
done
