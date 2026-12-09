#include "Dashboard.h"
#include "../config/Config.h"
#include "Icons.h"

// Layout: 10 px header, then four equal 63x26 tiles
constexpr int16_t HEADER_H = 10;
constexpr int16_t TILE_W = 63;
constexpr int16_t TILE_H = 26;
constexpr int16_t COL_X[2] = {0, 65};
constexpr int16_t ROW_Y[2] = {11, 38};
constexpr uint8_t MAX_VALUE_CHARS = 7;
constexpr int32_t MAX_SIGMA_SHOWN = 999;  // 9.99 C keeps the unit line inside the tile

// Pixel width of n characters in the 6x8 built-in font
static int16_t textWidth(uint8_t n) {
  return n ? n * 6 - 1 : 0;
}

Dashboard::Dashboard() : oled_(SCREEN_W, SCREEN_H, &Wire, -1) {}

bool Dashboard::begin() {
  if (!oled_.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) return false;
  oled_.cp437(true);
  return true;
}

void Dashboard::showBoot(bool ahtOk, bool bmpOk) {
  oled_.clearDisplay();
  oled_.setTextSize(1);
  oled_.setTextColor(SSD1306_WHITE);
  oled_.setCursor(19, 3);
  oled_.print(F("WEATHER STATION"));
  oled_.drawFastHLine(0, 14, SCREEN_W, SSD1306_WHITE);
  oled_.setCursor(4, 24);
  oled_.print(F("AHT10  0x38  "));
  oled_.print(ahtOk ? F("OK") : F("FAIL"));
  oled_.setCursor(4, 36);
  oled_.print(F("BMP280 0x76  "));
  oled_.print(bmpOk ? F("OK") : F("FAIL"));
  oled_.setCursor(4, 50);
  oled_.print(F("Reading sensors..."));
  oled_.display();
}

void Dashboard::draw(const WeatherData &d, uint8_t progress) {
  oled_.clearDisplay();
  drawHeader(progress);
  oled_.setTextSize(1);
  oled_.setTextColor(SSD1306_WHITE);

  // CP437 font: 0xF1 is plus-minus, 0xF8 is the degree sign
  char unit[12];
  if (d.tempSigma100 != NO_DATA) {
    unit[0] = '\xF1';
    formatFixed(unit + 1, min(d.tempSigma100, MAX_SIGMA_SHOWN), 2);
    strcat_P(unit, PSTR("\xF8" "C"));
  } else {
    strcpy_P(unit, PSTR("\xF8" "C"));
  }
  drawTile(COL_X[0], ROW_Y[0], ICON_THERMO, d.tempC100, 2, unit);

  strcpy_P(unit, PSTR("% RH"));
  drawTile(COL_X[1], ROW_Y[0], ICON_DROP, d.humidity100, 2, unit);

  strcpy_P(unit, PSTR("hPa MSL"));
  drawTile(COL_X[0], ROW_Y[1], ICON_GAUGE, d.mslPa, 2, unit);

  strcpy_P(unit, PSTR("m"));
  drawTile(COL_X[1], ROW_Y[1], ICON_MOUNT, d.altitudeCm, 2, unit);

  oled_.display();
}

void Dashboard::drawHeader(uint8_t progress) {
  oled_.fillRect(0, 0, SCREEN_W, HEADER_H, SSD1306_WHITE);
  oled_.setTextSize(1);
  oled_.setTextColor(SSD1306_BLACK);
  oled_.setCursor(2, 1);
  oled_.print(F("WEATHER STATION"));

  // Progress bar until the next sample
  uint8_t fill = (uint8_t)((min(progress, (uint8_t)100) * 26U) / 100U);
  oled_.drawRect(96, 2, 30, 6, SSD1306_BLACK);
  oled_.fillRect(98, 4, fill, 2, SSD1306_BLACK);
}

// One reading: icon on the left, value and unit right-aligned
void Dashboard::drawTile(int16_t x, int16_t y, const uint8_t *icon, int32_t value, uint8_t dec,
                         const char *unit) {
  char buf[12];
  formatFixed(buf, value, dec);
  if (strlen(buf) > MAX_VALUE_CHARS && dec > 0) formatFixed(buf, scaleDown(value, 10), dec - 1);  // drop a decimal if too wide

  oled_.drawRoundRect(x, y, TILE_W, TILE_H, 3, SSD1306_WHITE);
  oled_.drawBitmap(x + 3, y + (TILE_H - ICON_SIZE) / 2, icon, ICON_SIZE, ICON_SIZE, SSD1306_WHITE);

  int16_t right = x + TILE_W - 4;
  oled_.setCursor(right - textWidth(strlen(buf)), y + 5);
  oled_.print(buf);
  oled_.setCursor(right - textWidth(strlen(unit)), y + 15);
  oled_.print(unit);
}
