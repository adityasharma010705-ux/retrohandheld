#include <Arduino.h>
#include <Wire.h>
#include <SPI.h>
#include <SD.h>
#include <TFT_eSPI.h>
#include <PCF8574.h>
#include "pinmap.h"

TFT_eSPI tft;
PCF8574 expander(PCF8574_ADDR);

static bool pinMapConfigured() {
  return TFT_CS_PIN >= 0 && TFT_DC_PIN >= 0 && TFT_RST_PIN >= 0 &&
         SD_CS_PIN >= 0 && SD_SCK_PIN >= 0 && SD_MOSI_PIN >= 0 &&
         SD_MISO_PIN >= 0 && I2C_SDA_PIN >= 0 && I2C_SCL_PIN >= 0 &&
         JOY_L_X_PIN >= 0 && JOY_L_Y_PIN >= 0 && JOY_R_X_PIN >= 0 &&
         JOY_R_Y_PIN >= 0;
}

void setup() {
  Serial.begin(115200);
  delay(250);
  Serial.println("\nRetroHandheld hardware bring-up");

  // No hardware peripherals are initialized until the pin map is reviewed.
  if (!pinMapConfigured()) {
    Serial.println("GPIO pin map is intentionally unset. Review include/pinmap.h.");
    return;
  }

  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  bool expanderOk = expander.begin();

  SPI.begin(SD_SCK_PIN, SD_MISO_PIN, SD_MOSI_PIN, SD_CS_PIN);
  bool sdOk = SD.begin(SD_CS_PIN);

  tft.init();
  tft.setRotation(1);
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextSize(2);
  tft.drawString("RetroHandheld", 12, 12);
  tft.drawString("Hardware test", 12, 42);
  tft.setTextColor(expanderOk ? TFT_GREEN : TFT_RED, TFT_BLACK);
  tft.drawString(expanderOk ? "PCF8574: OK" : "PCF8574: FAIL", 12, 90);
  tft.setTextColor(sdOk ? TFT_GREEN : TFT_RED, TFT_BLACK);
  tft.drawString(sdOk ? "SD: OK" : "SD: FAIL", 12, 125);
  Serial.printf("PCF8574: %s | SD: %s\n", expanderOk ? "OK" : "FAIL", sdOk ? "OK" : "FAIL");
}

void loop() {
  if (!pinMapConfigured()) {
    delay(1000);
    return;
  }
  Serial.printf("Joystick ADC L(%d,%d) R(%d,%d)\n",
    analogRead(JOY_L_X_PIN), analogRead(JOY_L_Y_PIN),
    analogRead(JOY_R_X_PIN), analogRead(JOY_R_Y_PIN));
  delay(250);
}
