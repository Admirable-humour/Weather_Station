// Shared snapshot of the latest readings, NO_DATA means invalid
#pragma once

#include <Arduino.h>
#include "../math/FixedMath.h"

struct WeatherData {
  int32_t tempC100 = NO_DATA;      // 0.01 C
  int32_t tempSigma100 = NO_DATA;  // 0.01 C
  int32_t humidity100 = NO_DATA;   // 0.01 %RH
  int32_t pressurePa = NO_DATA;    // station pressure, Pa
  int32_t mslPa = NO_DATA;         // mean sea level pressure, Pa
  int32_t altitudeCm = NO_DATA;    // cm
  bool ahtHealthy = false;
  bool bmpHealthy = false;
};
