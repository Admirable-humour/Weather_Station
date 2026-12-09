#include "FixedMath.h"
#include "../config/Config.h"

// Bitwise integer square root
uint16_t isqrt32(uint32_t n) {
  uint32_t root = 0;
  uint32_t bit = 1UL << 30;
  while (bit > n) bit >>= 2;
  while (bit) {
    if (n >= root + bit) {
      n -= root + bit;
      root = (root >> 1) + bit;
    } else {
      root >>= 1;
    }
    bit >>= 2;
  }
  return (uint16_t)root;
}

// ln(a/b) in Q16 using ln(a/b) = 2*atanh((a-b)/(a+b))
static int32_t lnRatioQ16(int32_t a, int32_t b) {
  int32_t r = ((a - b) * 16384L) / ((a + b) >> 2);
  int32_t r2 = (r * r) >> 16;
  int32_t term = r;
  int32_t sum = r;
  for (int32_t k = 3; k <= 11; k += 2) {
    term = (term * r2) >> 16;
    sum += term / k;
  }
  return sum * 2;
}

// Height in cm for a layer at temperature tK100 (R/g = 29.27 m/K)
static int32_t layerHeightCm(int32_t tK100, int32_t lnQ16) {
  int32_t kCm = (tK100 * 2927L) / 100;
  return ((kCm >> 6) * lnQ16) >> 10;
}

// Hypsometric equation, second pass uses the mean layer temperature (6.5 K/km lapse)
int32_t altitudeCm(int32_t pPa, int32_t tC100) {
  int32_t lnQ16 = lnRatioQ16(SEA_LEVEL_PA, pPa);
  int32_t tK100 = tC100 + 27315L;
  int32_t h = layerHeightCm(tK100, lnQ16);
  tK100 += (h * 13) / 4000;
  return layerHeightCm(tK100, lnQ16);
}

// P0 = P * exp(h / (R*Tmean/g)), Tmean is halfway down an assumed 6.5 K/km lapse
int32_t mslPressurePa(int32_t pPa, int32_t tC100, int32_t elevM) {
  int32_t hDm = elevM * 10;
  int32_t tK100 = tC100 + 27315L + (hDm * 13) / 400;
  int32_t kDm = (tK100 * 2927L) / 1000;

  // Exponent in Q16, magnitude computed unsigned to avoid overflow
  int32_t x = (int32_t)(((uint32_t)labs(hDm) << 16) / (uint32_t)kDm);
  if (hDm < 0) x = -x;

  // exp(x) - 1 by Taylor series, x <= ~0.62 for elevations up to 4500 m keeps term*x in 32 bits
  int32_t term = x;
  int32_t sum = x;
  for (int32_t k = 2; k <= 6; k++) {
    term = ((term * x) >> 16) / k;
    sum += term;
  }

  // P * (exp(x) - 1) done unsigned so the product cannot overflow
  uint32_t delta = ((uint32_t)(pPa >> 1) * (uint32_t)labs(sum)) >> 15;
  return sum >= 0 ? pPa + (int32_t)delta : pPa - (int32_t)delta;
}

void formatFixed(char *buf, int32_t v, uint8_t dec) {
  if (v == NO_DATA) {
    strcpy_P(buf, PSTR("--.-"));
    return;
  }
  if (v < 0) {
    *buf++ = '-';
    v = -v;
  }
  int32_t div = 1;
  for (uint8_t i = 0; i < dec; i++) div *= 10;

  ltoa(v / div, buf, 10);
  if (dec == 0) return;

  // Append zero-padded fraction digits
  buf += strlen(buf);
  *buf++ = '.';
  int32_t frac = v % div;
  for (uint8_t i = dec; i > 0; i--) {
    buf[i - 1] = '0' + (frac % 10);
    frac /= 10;
  }
  buf[dec] = '\0';
}
