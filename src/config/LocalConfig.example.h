// Local station settings.
// Copy this file to LocalConfig.h and update the values for your location.
#pragma once

#include <Arduino.h>

// Local sea-level pressure (QNH) in Pa for accurate altitude calculation.
// Standard atmosphere default: 101325 Pa (1013.25 hPa).
constexpr int32_t SEA_LEVEL_PA = 101325L;

// Height of the station above mean sea level in metres, used for MSL pressure reduction.
// Valid range: -500 m to 4500 m.
constexpr int32_t STATION_ELEVATION_M = 0;
