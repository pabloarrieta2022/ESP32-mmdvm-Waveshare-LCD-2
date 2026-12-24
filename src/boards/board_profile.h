/*
 * ESP32 MMDVM Hotspot
 * Copyright (c) 2025-2026 PD2EMC and PD8JO
 *
 * Amateur Radio Non-Commercial License: free for licensed radio amateurs,
 * no commercial use without the written consent of the authors.
 * See LICENSE in the project root:
 * https://github.com/javastraat/esp32_mmdvm_hotspot
 */

#ifndef BOARD_PROFILE_H
#define BOARD_PROFILE_H

enum class BoardDisplay {
  None,
  OledSsd1306I2c,     // SSD1306 128x64 OLED on I2C
  TftSt7789Spi
};

struct BoardProfile {
  // Identity
  const char*  id;              // short, stable ID, e.g. "eth-elite"
  const char*  name;            // human-readable name

  // Capabilities
  BoardDisplay display;
  bool         hasEthernet;     // W5500 SPI Ethernet
  bool         hasSdCard;
  bool         hasEncoder;      // rotary encoder
  bool         hasBattery;      // battery voltage measurement

  // Status LED and button
  int ledPin;
  int buttonPin;

  // OLED (I2C)
  int i2cSdaPin;
  int i2cSclPin;
  int oledI2cAddress;
  int oledWidth;
  int oledHeight;

  // SD card (SPI)
  int spiMisoPin;
  int spiMosiPin;
  int spiSclkPin;
  int sdCsPin;

  // Ethernet (W5500, SPI)
  int ethMisoPin;
  int ethMosiPin;
  int ethSclkPin;
  int ethCsPin;
  int ethIntPin;
  int ethRstPin;                // -1 = not connected
  int ethAddr;

  // MMDVM modem
  int mmdvmRxPin;               // ESP32 RX from modem TX
  int mmdvmTxPin;               // ESP32 TX to modem RX
  int mmdvmBootPin;             // STM32 BOOT0
  int mmdvmResetPin;            // STM32 NRST
  int mmdvmWakeupPin;

  // --- Added for TFT boards. -1 = not present. Every profile must set these explicitly
  //     (an omitted field would become 0, which is a real GPIO).
  int button2Pin;               // second button (next screen)
  int batteryPin;               // battery voltage ADC (1:2 divider)
  int encoderAPin;              // rotary encoder
  int encoderBPin;

  // Integrated TFT on the same SPI bus as the microSD card.
  int tftPowerPin;
  int tftBacklightPin;
  int tftRstPin;
  int tftCsPin;
  int tftDcPin;
  int tftWidth;
  int tftHeight;
  int tftRotation;
  int tftSclkPin;
  int tftMosiPin;

  // CST816D on I2C.
  int touchSdaPin;
  int touchSclPin;
  int touchIrqPin;
};

#endif // BOARD_PROFILE_H
