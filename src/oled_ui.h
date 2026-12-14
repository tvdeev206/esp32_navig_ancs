#pragma once

#include <Arduino.h>
#include "nav_parser.h"

class OledNavUI {
 public:
  bool begin(uint8_t sdaPin, uint8_t sclPin, uint8_t i2cAddr = 0x3C);

  void showWaitingForPair(const char* bleName);
  void showConnectedReady();
  void showInstruction(const NavInstruction& nav, bool bleConnected);

  // Smooth pixel-based horizontal marquee for long Vietnamese UTF-8 street names
  void tick(const NavInstruction& nav, bool bleConnected);

 private:
  bool ready_ = false;
  int16_t scrollPx_ = 0;
  int16_t streetWidthPx_ = 0;
  uint32_t lastScrollMs_ = 0;
  String lastStreet_;
};
