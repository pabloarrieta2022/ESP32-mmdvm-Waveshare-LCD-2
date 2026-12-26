/*
 * ESP32 MMDVM Hotspot
 * Copyright (c) 2025-2026 PD2EMC and PD8JO
 * Amateur Radio Non-Commercial License - see LICENSE
 */
#include "src/boards/lcd2_sensors.h"
#include "src/boards/board_waveshare_lcd2.h"
#include <Arduino.h>
#include <Preferences.h>
#include <Wire.h>

static constexpr uint8_t QMI_ADDRESS = 0x6B;
static constexpr uint8_t WHO_AM_I = 0x00;
static constexpr uint8_t CTRL1 = 0x02;
static constexpr uint8_t CTRL2 = 0x03;
static constexpr uint8_t CTRL3 = 0x04;
static constexpr uint8_t CTRL7 = 0x08;
static constexpr uint8_t AX_L = 0x35;
static constexpr uint32_t IMU_PERIOD_MS = 200;
static constexpr uint32_t IMU_RETRY_MS = 5000;
static constexpr uint32_t BATTERY_PERIOD_MS = 1000;

static Lcd2Sensors sample;
static portMUX_TYPE sampleLock = portMUX_INITIALIZER_UNLOCKED;
static bool busReady = false;
static bool imuConfigured = false;
static uint32_t imuNext = 0;
static uint32_t batteryNext = 0;
static int16_t batteryOffsetMv = 0;

static bool readRegisters(uint8_t reg, uint8_t *data, uint8_t count) {
  Wire.beginTransmission(QMI_ADDRESS);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(QMI_ADDRESS, count) != count) return false;
  return Wire.readBytes(data, count) == count;
}

static bool writeRegister(uint8_t reg, uint8_t value) {
  Wire.beginTransmission(QMI_ADDRESS);
  Wire.write(reg);
  Wire.write(value);
  return Wire.endTransmission() == 0;
}

static bool configureImu() {
  uint8_t id = 0;
  return readRegisters(WHO_AM_I, &id, 1) && id == 0x05 &&
         writeRegister(CTRL7, 0x00) &&
         writeRegister(CTRL1, 0x40) &&               // register address auto-increment
         writeRegister(CTRL2, 0x15) &&               // +/-4 g, 250 Hz
         writeRegister(CTRL3, 0x55) &&               // +/-512 degrees/second, 250 Hz
         writeRegister(CTRL7, 0x03);                 // enable accelerometer and gyroscope
}

static int16_t signedWord(const uint8_t *p) {
  return static_cast<int16_t>(static_cast<uint16_t>(p[0]) |
                              (static_cast<uint16_t>(p[1]) << 8));
}

void lcd2SensorsBegin(bool touchBusReady) {
  busReady = touchBusReady;
  Preferences cal;
  if (cal.begin("lcd2bat", true)) {
    const int16_t savedOffset = cal.getShort("offset");
    if (abs(savedOffset) <= LCD2_BATTERY_MAX_OFFSET_MV) batteryOffsetMv = savedOffset;
    cal.end();
  }
  analogSetPinAttenuation(LCD2_BATTERY_ADC_PIN, ADC_11db);
  imuNext = batteryNext = millis();
}

Lcd2Sensors lcd2SensorsSnapshot() {
  portENTER_CRITICAL(&sampleLock);
  const Lcd2Sensors copy = sample;
  portEXIT_CRITICAL(&sampleLock);
  return copy;
}

Lcd2CalibrationResult lcd2BatteryCalibrate(uint16_t referenceMv) {
  const Lcd2Sensors reading = lcd2SensorsSnapshot();
  if (!reading.batteryValid || millis() - reading.batterySampleMs > 3000) return Lcd2CalibrationResult::NoReading;
  if (referenceMv < LCD2_BATTERY_REF_MIN_MV || referenceMv > LCD2_BATTERY_REF_MAX_MV)
    return Lcd2CalibrationResult::ReferenceRange;
  const int offset = static_cast<int>(referenceMv) - reading.batteryRawMv;
  if (abs(offset) > LCD2_BATTERY_MAX_OFFSET_MV) return Lcd2CalibrationResult::OffsetRange;
  Preferences cal;
  if (!cal.begin("lcd2bat", false)) return Lcd2CalibrationResult::StorageError;
  const bool saved = cal.putShort("offset", static_cast<int16_t>(offset)) == sizeof(batteryOffsetMv);
  cal.end();
  if (!saved) return Lcd2CalibrationResult::StorageError;
  batteryOffsetMv = offset;
  portENTER_CRITICAL(&sampleLock);
  sample.batteryMv = referenceMv;
  sample.batteryOffsetMv = batteryOffsetMv;
  portEXIT_CRITICAL(&sampleLock);
  return Lcd2CalibrationResult::Saved;
}

void lcd2SensorsPoll(bool holdBattery) {
  const uint32_t now = millis();
  const bool readBattery = !holdBattery && static_cast<int32_t>(now - batteryNext) >= 0;
  const bool readImu = busReady && static_cast<int32_t>(now - imuNext) >= 0;
  if (!readBattery && !readImu) return;

  Lcd2Sensors next = lcd2SensorsSnapshot();
  if (readBattery) {
    batteryNext = now + BATTERY_PERIOD_MS;
    uint32_t sum = 0;
    for (int i = 0; i < 8; i++) sum += analogReadMilliVolts(LCD2_BATTERY_ADC_PIN);
    const uint32_t mv = (sum * 3 + 4) / 8;           // 200 kOhm / 100 kOhm VBAT divider
    next.batterySampleMs = now;
    next.batteryOffsetMv = batteryOffsetMv;
    next.batteryValid = mv >= 2500 && mv <= 4450;
    next.batteryRawMv = next.batteryValid ? static_cast<uint16_t>(mv) : 0;
    next.batteryMv = next.batteryValid ? static_cast<int>(mv) + batteryOffsetMv : 0;
  }
  if (readImu) {
    if (!imuConfigured) {
      imuConfigured = configureImu();
      imuNext = now + (imuConfigured ? IMU_PERIOD_MS : IMU_RETRY_MS);
    } else {
      uint8_t raw[12];
      next.imuValid = readRegisters(AX_L, raw, sizeof(raw));
      if (next.imuValid) {
        for (int axis = 0; axis < 3; axis++) {
          next.accelerationG[axis] = signedWord(raw + axis * 2) / 8192.0f;
          next.rotationDps[axis] = signedWord(raw + 6 + axis * 2) / 64.0f;
        }
        imuNext = now + IMU_PERIOD_MS;
      } else {
        imuConfigured = false;
        imuNext = now + IMU_RETRY_MS;
      }
    }
  }
  portENTER_CRITICAL(&sampleLock);
  sample = next;
  portEXIT_CRITICAL(&sampleLock);
}
