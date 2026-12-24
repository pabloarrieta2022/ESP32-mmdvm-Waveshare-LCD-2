/*
 * ESP32 MMDVM Hotspot
 * Copyright (c) 2025-2026 PD2EMC and PD8JO
 *
 * Amateur Radio Non-Commercial License: free for licensed radio amateurs,
 * no commercial use without the written consent of the authors.
 * See LICENSE in the project root:
 * https://github.com/javastraat/esp32_mmdvm_hotspot
 */

#ifndef BOARD_H
#define BOARD_H

#include "src/boards/board_waveshare_lcd2.h"

#define BOARD_HAS_TFT 1
#define BOARD_HAS_SQLITE 1
#define BOARD_ID WAVESHARE_LCD2_ID
inline constexpr const BoardProfile& BOARD = BOARD_PROFILE_WAVESHARE_LCD2;

#endif
