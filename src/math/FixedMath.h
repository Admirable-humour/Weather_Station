// Integer helpers so the sketch never links the soft-float library
#pragma once

#include <Arduino.h>

// Marks a missing or rejected reading
constexpr int32_t NO_DATA = -2147483647L - 1;

// Division rounded to nearest, b must be positive
inline int32_t divRound(int32_t a, int32_t b) {
  return (a >= 0 ? a + b / 2 : a - b / 2) / b;
}

// Rescale a reading while keeping NO_DATA intact
inline int32_t scaleDown(int32_t v, int32_t f) {
  return v == NO_DATA ? NO_DATA : divRound(v, f);
}

uint16_t isqrt32(uint32_t n);

// Altitude in cm from pressure in Pa and temperature in 0.01 C
int32_t altitudeCm(int32_t pPa, int32_t tC100);

// Station pressure reduced to mean sea level in Pa
int32_t mslPressurePa(int32_t pPa, int32_t tC100, int32_t elevM);

// Writes v as a decimal with dec places, e.g. (2534, 2) -> "25.34"
void formatFixed(char *buf, int32_t v, uint8_t dec);
