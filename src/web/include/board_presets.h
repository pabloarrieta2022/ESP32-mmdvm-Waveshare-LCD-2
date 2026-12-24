/*
 * ESP32 MMDVM Hotspot
 * Copyright (c) 2025-2026 PD2EMC and PD8JO
 *
 * Amateur Radio Non-Commercial License: free for licensed radio amateurs,
 * no commercial use without the written consent of the authors.
 * See LICENSE in the project root:
 * https://github.com/javastraat/esp32_mmdvm_hotspot
 */

/*
 * board_presets.h - Modem wiring presets for known boards (Modem Settings + Setup wizard)
 *
 * rx/tx/boot/reset/wakeup = modem pins, flip = screen rotated 180° (the commercial board's panel is
 * mounted the other way), encA/encB = rotary encoder pins (-1 = none).
 */

#ifndef WEB_BOARD_PRESETS_H
#define WEB_BOARD_PRESETS_H

#include "src/boards/board.h"

struct PinPreset { const char *name; int rx, tx, boot, reset, wakeup, flip, encA, encB; };

static const PinPreset PIN_PRESETS[] = {
  {"Waveshare LCD-2 + MMDVM HS (UART)", BOARD.mmdvmRxPin, BOARD.mmdvmTxPin, -1, -1,
    -1, 0, BOARD.encoderAPin, BOARD.encoderBPin},
  {"Waveshare LCD-2 + MMDVM HS (UART + BOOT0/RESET)", BOARD.mmdvmRxPin, BOARD.mmdvmTxPin,
    LCD2_BOOT0_OPTION, LCD2_RESET_OPTION, -1, 0, BOARD.encoderAPin, BOARD.encoderBPin},
};
static const int PIN_PRESET_COUNT = sizeof(PIN_PRESETS) / sizeof(PIN_PRESETS[0]);

// Index of the preset that matches the current modem pins, -1 = custom
inline int currentPinPreset(int rx, int tx, int boot, int reset, int wakeup) {
  int match = -1;
  for (int i = 0; i < PIN_PRESET_COUNT; i++) {
    const PinPreset &p = PIN_PRESETS[i];
    if (p.rx == rx && p.tx == tx && p.boot == boot && p.reset == reset && p.wakeup == wakeup) match = i;
  }
  return match;
}

#endif // WEB_BOARD_PRESETS_H
