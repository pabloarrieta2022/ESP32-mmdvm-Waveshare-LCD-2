/*
 * ESP32 MMDVM Hotspot
 * Copyright (c) 2025-2026 PD2EMC and PD8JO
 * Amateur Radio Non-Commercial License - see LICENSE
 */
#pragma once

#include <stdint.h>

struct TouchPoint {
  int16_t x;
  int16_t y;
};

bool touchBegin();
// True only while a valid point is available, in LCD landscape coordinates.
bool touchPoll(TouchPoint &point, bool flipped);
