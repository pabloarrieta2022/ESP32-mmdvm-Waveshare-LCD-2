/*
 * ESP32 MMDVM Hotspot
 * Copyright (c) 2025-2026 PD2EMC and PD8JO
 *
 * Amateur Radio Non-Commercial License: free for licensed radio amateurs,
 * no commercial use without the written consent of the authors.
 * See LICENSE in the project root:
 * https://github.com/javastraat/esp32_mmdvm_hotspot
 */

#pragma once

#include "src/boards/board_profile.h"

#define WAVESHARE_LCD2_ID "waveshare-lcd2"

inline constexpr int LCD2_BOOT0_OPTION = 16;
inline constexpr int LCD2_RESET_OPTION = 21;
inline constexpr int LCD2_BATTERY_ADC_PIN = 5;
inline constexpr int LCD2_WIDTH = 320;
inline constexpr int LCD2_HEIGHT = 240;
inline constexpr int LCD2_CONTENT_HEIGHT = 170;

inline constexpr BoardProfile BOARD_PROFILE_WAVESHARE_LCD2 = {
  WAVESHARE_LCD2_ID, "Waveshare ESP32-S3-Touch-LCD-2",
  BoardDisplay::TftSt7789Spi,
  /* Ethernet, microSD, external encoder, battery monitoring */ false, true, true, false,
  /* status LED, encoder switch */ -1, 4,
  /* external OLED */ -1, -1, 0x3C, 128, 64,
  /* microSD MISO, MOSI, SCLK, CS */ 40, 38, 39, 41,
  /* Ethernet MISO, MOSI, SCLK, CS, INT, reset, address */ -1, -1, -1, -1, -1, -1, 1,
  /* modem RX, TX, BOOT0, reset, wakeup */ 44, 43, -1, -1, -1,
  /* second button, battery ADC, encoder A and B */ -1, -1, 6, 7,
  /* LCD power, backlight, reset, CS, DC */ -1, 1, -1, 45, 42,
  /* LCD native width, height, rotation, SCLK, MOSI */ LCD2_HEIGHT, LCD2_WIDTH, 1, 39, 38,
  /* touch SDA, SCL, IRQ */ 48, 47, 46,
};
