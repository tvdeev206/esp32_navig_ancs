#include "oled_ui.h"
#include <Wire.h>
#include <U8g2lib.h>
#include "nav_icons.h"

// Full-buffer Hardware I2C SSD1306 128x64 driver
static U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);

bool OledNavUI::begin(uint8_t sdaPin, uint8_t sclPin, uint8_t i2cAddr) {
  Wire.begin(sdaPin, sclPin);
  u8g2.setI2CAddress(static_cast<uint8_t>(i2cAddr << 1));
  ready_ = u8g2.begin();
  if (ready_) {
    u8g2.enableUTF8Print();
    u8g2.clearBuffer();
    u8g2.sendBuffer();
  }
  return ready_;
}

void OledNavUI::showWaitingForPair(const char* bleName) {
  if (!ready_) return;
  u8g2.clearBuffer();
  u8g2.setDrawColor(1);

  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.drawStr(0, 9, "ANCS NAV HUD   [PAIR]");
  u8g2.drawHLine(0, 11, 128);

  u8g2.setFont(u8g2_font_unifont_t_vietnamese2);
  u8g2.setCursor(0, 29);
  u8g2.print("Kết nối BLE iPhone:");

  u8g2.setFont(u8g2_font_6x12_tf);
  u8g2.setCursor(0, 44);
  u8g2.print("> ");
  u8g2.print(bleName);

  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.drawStr(0, 60, "Bat Share Notifs");
  u8g2.sendBuffer();
}

void OledNavUI::showConnectedReady() {
  if (!ready_) return;
  u8g2.clearBuffer();
  u8g2.setDrawColor(1);

  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.drawStr(0, 9, "ANCS NAV HUD   [LINK]");
  u8g2.drawHLine(0, 11, 128);

  u8g2.setFont(u8g2_font_unifont_t_vietnamese2);
  u8g2.setCursor(4, 32);
  u8g2.print("Đã kết nối iPhone!");
  u8g2.setCursor(2, 52);
  u8g2.print("Mở Maps & khóa máy");
  u8g2.sendBuffer();
}

void OledNavUI::showInstruction(const NavInstruction& nav, bool bleConnected) {
  if (!ready_ || !nav.valid) return;

  u8g2.setFont(u8g2_font_unifont_t_vietnamese2);
  if (nav.streetText != lastStreet_) {
    lastStreet_ = nav.streetText;
    streetWidthPx_ = u8g2.getUTF8Width(nav.streetText.c_str());
    scrollPx_ = 0;
    lastScrollMs_ = millis();
  }

  u8g2.clearBuffer();
  u8g2.setDrawColor(1);

  // Header bar (y = 0..10)
  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.drawStr(0, 9, nav.appName.substring(0, 14).c_str());
  u8g2.drawStr(98, 9, bleConnected ? "[BLE]" : "[SIM]");
  u8g2.drawHLine(0, 11, 128);

  // Left: 34x34 vector turn arrow
  drawManeuverIcon(u8g2, 2, 13, nav.maneuver);

  // Right: Big bold distance + action label
  u8g2.setFont(u8g2_font_helvB14_tf);
  u8g2.drawStr(42, 30, nav.distanceText.substring(0, 7).c_str());

  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.drawStr(42, 43, nav.actionLabel.substring(0, 14).c_str());

  // Divider above Vietnamese street line
  u8g2.drawHLine(0, 47, 128);

  // Bottom bar: Full accented Vietnamese UTF-8 street name with smooth pixel clipping
  u8g2.setFont(u8g2_font_unifont_t_vietnamese2);
  u8g2.setClipWindow(0, 48, 127, 63);
  if (streetWidthPx_ <= 128) {
    u8g2.setCursor(0, 61);
    u8g2.print(nav.streetText);
  } else {
    const int16_t gapPx = 28;
    const int16_t cyclePx = streetWidthPx_ + gapPx;
    int16_t x1 = -scrollPx_;
    u8g2.setCursor(x1, 61);
    u8g2.print(nav.streetText);
    u8g2.setCursor(x1 + cyclePx, 61);
    u8g2.print(nav.streetText);
  }
  u8g2.setMaxClipWindow();

  u8g2.sendBuffer();
}

void OledNavUI::tick(const NavInstruction& nav, bool bleConnected) {
  if (!ready_ || !nav.valid) return;
  if (streetWidthPx_ <= 128) return;

  if (millis() - lastScrollMs_ >= 60) {
    lastScrollMs_ = millis();
    const int16_t cyclePx = streetWidthPx_ + 28;
    scrollPx_ = (scrollPx_ + 2) % cyclePx;
    showInstruction(nav, bleConnected);
  }
}
