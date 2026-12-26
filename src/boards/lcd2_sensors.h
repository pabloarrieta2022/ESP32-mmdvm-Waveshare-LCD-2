#pragma once

#include <stdint.h>

struct Lcd2Sensors {
  bool batteryValid = false;
  uint16_t batteryRawMv = 0;
  uint16_t batteryMv = 0;
  int16_t batteryOffsetMv = 0;
  uint32_t batterySampleMs = 0;
  bool imuValid = false;
  float accelerationG[3] = {};
  float rotationDps[3] = {};
};

// Call only from the display task, which also owns the touch I2C bus.
void lcd2SensorsBegin(bool touchBusReady);
void lcd2SensorsPoll(bool holdBattery);
inline constexpr uint16_t LCD2_BATTERY_REF_MIN_MV = 3000;
inline constexpr uint16_t LCD2_BATTERY_REF_MAX_MV = 4250;
inline constexpr int16_t LCD2_BATTERY_MAX_OFFSET_MV = 250;
enum class Lcd2CalibrationResult { Saved, NoReading, ReferenceRange, OffsetRange, StorageError };
Lcd2CalibrationResult lcd2BatteryCalibrate(uint16_t referenceMv);

// Readers on any task receive a coherent snapshot.
Lcd2Sensors lcd2SensorsSnapshot();
