// Lightweight integer drivers for AHT10 and BMP280 with validation and recovery
#pragma once

#include <Arduino.h>

// Tracks consecutive failures for any sensor
class SensorHealth {
 public:
  bool online() const { return online_; }
  bool healthy() const { return online_ && failCount_ == 0; }

 protected:
  bool needsReinit(bool ok);
  bool online_ = false;
  uint8_t failCount_ = 0;
};

class AhtSensor : public SensorHealth {
 public:
  bool begin();
  // t in 0.01 C, h in 0.01 %RH
  bool read(int32_t &t, int32_t &h);

 private:
  bool readRaw(int32_t &t, int32_t &h);
};

class BmpSensor : public SensorHealth {
 public:
  bool begin();
  // t in 0.01 C, p in Pa, refTemp is the AHT10 reading or NO_DATA
  bool read(int32_t &t, int32_t &p, int32_t refTemp, int32_t bias);

 private:
  bool readCalibration();
  bool readRaw(int32_t &t, int32_t &p);
  bool plausible(int32_t t, int32_t p, int32_t refTemp, int32_t bias);
  int32_t compensateT(int32_t adcT);
  uint32_t compensateP(int32_t adcP) const;

  // Factory calibration from the sensor's NVM
  uint16_t digT1_ = 0;
  int16_t digT2_ = 0, digT3_ = 0;
  uint16_t digP1_ = 0;
  int16_t digP2_ = 0, digP3_ = 0, digP4_ = 0, digP5_ = 0;
  int16_t digP6_ = 0, digP7_ = 0, digP8_ = 0, digP9_ = 0;
  int32_t tFine_ = 0;

  // Plausibility state
  int32_t lastGoodP_ = 0;
  int32_t pCandidate_ = 0;
  uint8_t pConfirm_ = 0;
  int32_t lastRawP_ = 0;
  uint8_t stuckCount_ = 0;
};
