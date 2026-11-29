#include <Arduino.h>
#include <TFT_eSPI.h>
#include "pinmap.h"

TFT_eSPI tft;

static bool displayPinMapConfigured() {
  return TFT_CS_PIN >= 0 && TFT_DC_PIN >= 0 && TFT_RST_PIN >= 0 &&
         TFT_SCK_PIN >= 0 && TFT_MOSI_PIN >= 0;
}

static void drawDashboard() {
  const int w = tft.width();
  const int h = tft.height();
  const uint16_t bg = 0x0841;
  const uint16_t panel = 0x10A3;
  const uint16_t accent = 0x07FF;
  const uint16_t muted = 0x9CF3;

  tft.fillScreen(bg);
  tft.fillRect(0, 0, w, 42, 0x0000);
  tft.setTextColor(TFT_WHITE, 0x0000);
  tft.setTextSize(2);
  tft.drawString("RETROHANDHELD", 12, 12);
  tft.setTextColor(accent, 0x0000);
  tft.drawRightString("ESP32-S3", w - 12, 14, 2);

  tft.drawRoundRect(10, 54, w - 20, 74, 8, accent);
  tft.setTextColor(TFT_WHITE, bg);
  tft.drawString("WELCOME BACK", 22, 64, 2);
  tft.setTextColor(muted, bg);
  tft.drawString("Your retro game station", 22, 94, 2);

  const int gap = 8;
  const int cardW = (w - 28 - gap) / 2;
  const int cardY = 140;
  const int cardH = 62;
  tft.fillRoundRect(10, cardY, cardW, cardH, 7, panel);
  tft.fillRoundRect(18 + cardW, cardY, cardW, cardH, 7, panel);
  tft.setTextColor(accent, panel);
  tft.drawString("GAMES", 20, cardY + 10, 2);
  tft.setTextColor(TFT_WHITE, panel);
  tft.drawString("ROMs: --", 20, cardY + 36, 2);
  tft.setTextColor(accent, panel);
  tft.drawString("SYSTEM", 28 + cardW, cardY + 10, 2);
  tft.setTextColor(TFT_WHITE, panel);
  tft.drawString("ESP32-S3", 28 + cardW, cardY + 36, 2);

  tft.setTextColor(TFT_WHITE, bg);
  tft.drawString("QUICK MENU", 14, 216, 2);
  const char *items[] = {"Games Library", "Settings", "About"};
  for (int i = 0; i < 3; ++i) {
    const int y = 242 + i * 24;
    if (i == 0) {
      tft.fillRoundRect(10, y - 3, w - 20, 22, 5, 0x021F);
      tft.setTextColor(TFT_WHITE, 0x021F);
    } else {
      tft.setTextColor(muted, bg);
    }
    tft.drawString(items[i], 22, y, 2);
  }

  tft.drawFastHLine(10, h - 25, w - 20, 0x39E7);
  tft.setTextColor(muted, bg);
  tft.drawString("DISPLAY PREVIEW  |  INPUT NOT CONFIGURED", 12, h - 18, 1);
}

void setup() {
  Serial.begin(115200);
  delay(250);
  Serial.println("\\nRetroHandheld display dashboard");

  // Keep the display test isolated: no SD, touch, expander, ADC or audio
  // peripherals are started in this display-only stage.
  if (!displayPinMapConfigured()) {
    Serial.println("Display GPIO map is unset. Review include/pinmap.h; TFT not initialized.");
    return;
  }

  tft.init();
  tft.setRotation(1);
  drawDashboard();
  Serial.println("Dashboard drawn. This is a display test, not the game firmware.");
}

void loop() {
  delay(1000);
}
