/*
 * ESP32 MMDVM Hotspot
 * Copyright (c) 2025-2026 PD2EMC and PD8JO
 * Amateur Radio Non-Commercial License - see LICENSE
 */
#include "src/display/touch_cst816d.h"
#include "src/boards/board.h"
#include <Wire.h>

static constexpr uint8_t TOUCH_ADDRESS = 0x15;
static constexpr uint8_t FINGER_REGISTER = 0x02;
static bool busReady = false;

bool touchBegin() {
  busReady = Wire.begin(BOARD.touchSdaPin, BOARD.touchSclPin, 400000);
  if (busReady) Wire.setTimeOut(8);
  return busReady;
}

bool touchPoll(TouchPoint &point, bool flipped) {
  if (!busReady) return false;

  // The CST816D can sleep between touches and NACK while it is idle. A valid
  // frame contains the finger count and both coordinates in one transaction.
  Wire.beginTransmission(TOUCH_ADDRESS);
  Wire.write(FINGER_REGISTER);
  if (Wire.endTransmission() != 0) return false;
  uint8_t data[5];
  if (Wire.requestFrom(TOUCH_ADDRESS, sizeof(data)) != sizeof(data)) return false;
  if (Wire.readBytes(data, sizeof(data)) != sizeof(data) || (data[0] & 0x0F) != 1 ||
      (data[1] >> 6) == 1) return false;  // explicit lift event

  const int rawX = ((data[1] & 0x0F) << 8) | data[2];
  const int rawY = ((data[3] & 0x0F) << 8) | data[4];
  if (rawX >= LCD2_HEIGHT || rawY >= LCD2_WIDTH) return false;

  // Waveshare's rotation 1 is x=rawY, y=height-1-rawX.
  point.x = flipped ? LCD2_WIDTH - 1 - rawY : rawY;
  point.y = flipped ? rawX : LCD2_HEIGHT - 1 - rawX;
  return true;
}
