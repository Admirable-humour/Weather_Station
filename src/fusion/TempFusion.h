// Fixed-point scalar Kalman filter fusing AHT10 and BMP280 temperatures
#pragma once

#include <Arduino.h>
#include "../math/FixedMath.h"
#include "../config/Config.h"

class TempFusion {
 public:
  // Temperatures in 0.01 C, pass ok=false for a sensor with no valid reading
  void update(bool ahtOk, int32_t tAht, bool bmpOk, int32_t tBmp);
  bool valid() const;
  int32_t value() const { return x_; }
  // Total 1-sigma error: filter noise plus the calibration error it cannot average out
  int32_t sigma() const { return isqrt32((uint32_t)(p_ + sysVar_)); }
  int32_t bmpBias() const { return bias_; }

 private:
  bool outsideGate(int32_t y, int32_t r) const;
  void correct(int32_t z, int32_t r);
  int32_t x_ = 0;  // estimate in 0.01 C
  int32_t p_ = 0;  // variance in (0.01 C)^2
  int32_t sysVar_ = TEMP_SYS_VAR;
  bool ready_ = false;
  uint8_t ahtRejects_ = 0;
  uint8_t bmpRejects_ = 0;
  uint8_t staleSamples_ = 255;
  int32_t bias_ = 0;
  bool biasReady_ = false;
};
