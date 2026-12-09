// SSD1306 dashboard UI: status header plus a 2x2 grid of reading tiles
#pragma once

#include <Arduino.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "../model/WeatherData.h"

class Dashboard {
 public:
  Dashboard();
  bool begin();
  void showBoot(bool ahtOk, bool bmpOk);
  // progress is 0..100 percent of time until the next sample
  void draw(const WeatherData &d, uint8_t progress);

 private:
  void drawHeader(uint8_t progress);
  void drawTile(int16_t x, int16_t y, const uint8_t *icon, int32_t value, uint8_t dec,
                const char *unit);
  Adafruit_SSD1306 oled_;
};
