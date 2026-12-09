// Weather station: AHT10 + BMP280 with Kalman-fused temperature on SSD1306 OLED
// Target: Arduino Nano (ATmega328P), all devices on the same I2C bus, integer maths only

#include <Wire.h>
#include "src/config/Config.h"
#include "src/math/FixedMath.h"
#include "src/model/WeatherData.h"
#include "src/sensors/Sensors.h"
#include "src/fusion/TempFusion.h"
#include "src/display/Dashboard.h"

AhtSensor aht;
BmpSensor bmp;
TempFusion fusion;
Dashboard dashboard;
WeatherData data;

unsigned long lastSampleMs = 0;
unsigned long lastUiMs = 0;

// Print a fixed-point reading, or --.- when it is invalid
void printFixed(int32_t v, uint8_t dec) {
  char buf[14];
  formatFixed(buf, v, dec);
  Serial.print(buf);
}

void logSample(int32_t tAht, int32_t h, int32_t tBmp) {
  Serial.print(F("AHT T="));
  printFixed(tAht, 2);
  Serial.print(F(" H="));
  printFixed(h, 2);
  Serial.print(F(" | BMP T="));
  printFixed(tBmp, 2);
  Serial.print(F(" P="));
  printFixed(data.pressurePa, 2);
  Serial.print(F(" MSL="));
  printFixed(data.mslPa, 2);
  Serial.print(F(" | Fused T="));
  printFixed(data.tempC100, 2);
  Serial.print(F(" sd="));
  printFixed(data.tempSigma100, 2);
  Serial.print(F(" bias="));
  printFixed(fusion.bmpBias(), 2);
  Serial.print(F(" Alt="));
  printFixed(data.altitudeCm, 2);
  Serial.println();
}

void takeSample() {
  int32_t tAht = 0, h = 0, tBmp = 0, pPa = 0;

  // AHT10 first, then BMP280 cross-checked against it
  bool ahtOk = aht.read(tAht, h);
  bool bmpOk = bmp.read(tBmp, pPa, ahtOk ? tAht : NO_DATA, fusion.bmpBias());

  fusion.update(ahtOk, tAht, bmpOk, tBmp);

  // Publish only validated values
  bool tempOk = fusion.valid();
  data.tempC100 = tempOk ? fusion.value() : NO_DATA;
  data.tempSigma100 = tempOk ? fusion.sigma() : NO_DATA;
  data.humidity100 = ahtOk ? h : NO_DATA;
  data.pressurePa = bmpOk ? pPa : NO_DATA;
  data.mslPa = bmpOk ? mslPressurePa(pPa, tempOk ? data.tempC100 : ISA_TEMP_C100, STATION_ELEVATION_M) : NO_DATA;
  data.altitudeCm = (bmpOk && tempOk) ? altitudeCm(pPa, data.tempC100) : NO_DATA;
  data.ahtHealthy = aht.healthy();
  data.bmpHealthy = bmp.healthy();

  logSample(ahtOk ? tAht : NO_DATA, data.humidity100, bmpOk ? tBmp : NO_DATA);
}

void setup() {
  Serial.begin(SERIAL_BAUD);
  Wire.begin();

  if (!dashboard.begin()) {
    Serial.println(F("SSD1306 init failed"));
    for (;;) {}
  }

  bool ahtOk = aht.begin();
  bool bmpOk = bmp.begin();
  Serial.print(F("AHT10: "));
  Serial.println(ahtOk ? F("OK") : F("not found"));
  Serial.print(F("BMP280: "));
  Serial.println(bmpOk ? F("OK") : F("not found"));

  dashboard.showBoot(ahtOk, bmpOk);
  delay(1500);

  takeSample();
  lastSampleMs = millis();
  dashboard.draw(data, 0);
  lastUiMs = millis();
}

void loop() {
  unsigned long now = millis();

  if (now - lastSampleMs >= SAMPLE_INTERVAL_MS) {
    lastSampleMs = now;
    takeSample();
  }

  if (now - lastUiMs >= UI_REFRESH_MS) {
    lastUiMs = now;
    uint8_t progress = (uint8_t)(((now - lastSampleMs) * 100UL) / SAMPLE_INTERVAL_MS);
    dashboard.draw(data, progress);
  }
}