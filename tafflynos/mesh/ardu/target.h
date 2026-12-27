// SPDX-License-Identifier: GPL-3.0-or-later. Copyright (c) 2026 Daniel (GitHub: dhartmann1979)
// Was bei MeshCore sonst in variants/<board> steht. Das „Board“ ist TafflynOS, der Funk hängt am Modem.
#pragma once
#include <helpers/ArduinoHelpers.h>
#include <helpers/SensorManager.h>

#include "../modemfunk.h"

struct TafflynBoard : mesh::MainBoard {
  uint16_t getBattMilliVolts() override { return 0; }
  float getMCUTemperature() override;
  const char* getManufacturerName() const override { return "TafflynOS"; }
  void reboot() override;
  template <class T> void attachDynamicPrefs(T*) {}
  uint8_t getStartupReason() const override { return BD_STARTUP_NORMAL; }
};
extern TafflynBoard board;
extern ModemFunk radio_driver;
extern SensorManager sensors;
extern mesh::RTCClock& rtc_clock;
