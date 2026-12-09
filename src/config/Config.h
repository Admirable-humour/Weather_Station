// Project-wide settings, all values in fixed-point integer units
#pragma once

#include <Arduino.h>
#include "LocalConfig.h"

static_assert(STATION_ELEVATION_M >= -500 && STATION_ELEVATION_M <= 4500,
              "MSL maths is only valid from -500 m to 4500 m");

// I2C addresses
constexpr uint8_t AHT_ADDR = 0x38;
constexpr uint8_t OLED_ADDR = 0x3C;
constexpr uint8_t BMP_ADDR = 0x76;
constexpr uint8_t BMP280_CHIP_ID = 0x58;
constexpr uint8_t BME280_CHIP_ID = 0x60;

// Display geometry
constexpr uint8_t SCREEN_W = 128;
constexpr uint8_t SCREEN_H = 64;

// Timing
constexpr unsigned long SAMPLE_INTERVAL_MS = 60000UL;
constexpr unsigned long UI_REFRESH_MS = 1000UL;
constexpr unsigned long SERIAL_BAUD = 115200UL;

// Standard-atmosphere temperature used for MSL reduction if no valid temperature exists
constexpr int32_t ISA_TEMP_C100 = 1500;

// Kalman tuning, variances in (0.01 C)^2 so 10000 = 1 C^2
constexpr int32_t KF_Q = 1000;           // how much temperature may drift per sample (0.32 C)
constexpr int32_t KF_R_AHT = 900;        // AHT10 accuracy +/-0.3 C
constexpr int32_t KF_R_BMP = 2500;       // BMP280 after offset removal
constexpr int32_t KF_R_BMP_RAW = 10000;  // BMP280 accuracy +/-1.0 C, error floor when no offset is learned
constexpr int32_t TEMP_SYS_VAR = 900;    // AHT10 calibration error the filter cannot average out
constexpr int32_t KF_P_MAX = 100000L;    // cap keeps the maths inside 32 bits
constexpr int32_t KF_GATE_SIGMA_SQ = 9;  // reject readings outside 3 sigma
constexpr uint8_t KF_MAX_REJECTS = 3;
constexpr uint8_t MAX_STALE_SAMPLES = 3;

// BMP280 offset learning in 0.01 C
constexpr int32_t BIAS_DIV = 10;  // EMA with alpha = 1/10
constexpr int32_t MAX_BIAS = 300;

// Sanity limits (temperature in 0.01 C, pressure in Pa)
constexpr int32_t T_MIN = -4000;
constexpr int32_t T_MAX = 8500;
constexpr int32_t P_MIN_PA = 30000L;
constexpr int32_t P_MAX_PA = 110000L;
constexpr int32_t MAX_SENSOR_DT = 500;  // max AHT10 vs BMP280 temperature gap
constexpr int32_t MAX_P_STEP_PA = 300;  // max believable pressure change per sample
constexpr int32_t P_CONFIRM_BAND_PA = 100;
constexpr uint8_t P_CONFIRM_COUNT = 3;
constexpr uint8_t STUCK_LIMIT = 5;
constexpr uint8_t REINIT_AFTER_FAILS = 3;
