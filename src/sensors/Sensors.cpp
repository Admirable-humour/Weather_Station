#include "Sensors.h"
#include "../config/Config.h"
#include "../math/FixedMath.h"
#include "../i2c/I2cBus.h"

// BMP280 registers
constexpr uint8_t BMP_REG_CALIB = 0x88;
constexpr uint8_t BMP_REG_ID = 0xD0;
constexpr uint8_t BMP_REG_RESET = 0xE0;
constexpr uint8_t BMP_REG_STATUS = 0xF3;
constexpr uint8_t BMP_REG_CTRL_MEAS = 0xF4;
constexpr uint8_t BMP_REG_CONFIG = 0xF5;
constexpr uint8_t BMP_REG_DATA = 0xF7;
constexpr uint8_t BMP_CTRL_FORCED = 0x55;  // temp x2, pressure x16, forced mode
constexpr int32_t BMP_ADC_SKIPPED = 0x80000L;

// AHT10 status bits
constexpr uint8_t AHT_BUSY = 0x80;
constexpr uint8_t AHT_CALIBRATED = 0x08;

// Unsigned assembly avoids shifting into the sign bit of AVR's 16-bit int
static uint16_t le16(const uint8_t *b, uint8_t i) {
  return (uint16_t)((uint16_t)b[i + 1] << 8) | b[i];
}

// Returns true once enough consecutive failures pile up
bool SensorHealth::needsReinit(bool ok) {
  if (ok) {
    failCount_ = 0;
    return false;
  }
  return ++failCount_ >= REINIT_AFTER_FAILS;
}

// ---------- AHT10 ----------

bool AhtSensor::begin() {
  online_ = false;
  failCount_ = 0;

  const uint8_t reset = 0xBA;
  if (!i2cWrite(AHT_ADDR, &reset, 1)) return false;
  delay(20);

  // AHT10 calibrate command first, then the AHT20 variant as a fallback
  const uint8_t initCmds[2][3] = {{0xE1, 0x08, 0x00}, {0xBE, 0x08, 0x00}};
  for (uint8_t i = 0; i < 2 && !online_; i++) {
    uint8_t status = 0;
    if (i2cWrite(AHT_ADDR, initCmds[i], 3)) {
      delay(10);
      online_ = i2cRead(AHT_ADDR, &status, 1) && (status & AHT_CALIBRATED);
    }
  }
  return online_;
}

bool AhtSensor::readRaw(int32_t &t, int32_t &h) {
  if (!online_) return false;
  const uint8_t trigger[3] = {0xAC, 0x33, 0x00};
  if (!i2cWrite(AHT_ADDR, trigger, 3)) return false;

  // Conversion takes about 75 ms, then poll the busy bit
  uint8_t d[6];
  delay(80);
  for (uint8_t i = 0;; i++) {
    if (!i2cRead(AHT_ADDR, d, 6)) return false;
    if (!(d[0] & AHT_BUSY)) break;
    if (i >= 5) return false;
    delay(10);
  }

  uint32_t rawH = ((uint32_t)d[1] << 12) | ((uint32_t)d[2] << 4) | (d[3] >> 4);
  uint32_t rawT = ((uint32_t)(d[3] & 0x0F) << 16) | ((uint32_t)d[4] << 8) | d[5];

  // RH = raw*100/2^20 and T = raw*200/2^20 - 50, scaled to 0.01 units and rounded
  h = (int32_t)((rawH * 625UL + 32768UL) >> 16);
  t = (int32_t)((rawT * 625UL + 16384UL) >> 15) - 5000;
  return rawH != 0 && rawT != 0 && t > T_MIN && t < T_MAX && h <= 10000;
}

bool AhtSensor::read(int32_t &t, int32_t &h) {
  bool ok = readRaw(t, h);
  if (needsReinit(ok)) {
    Serial.println(F("Re-initialising AHT10"));
    begin();
    failCount_ = 1;  // stay flagged until a good reading
  }
  return ok;
}

// ---------- BMP280 ----------

bool BmpSensor::begin() {
  online_ = false;
  failCount_ = 0;
  stuckCount_ = 0;

  // Accept a genuine BMP280 and also a BME280 sold as a BMP280
  uint8_t id = 0;
  if (!i2cReadRegs(BMP_ADDR, BMP_REG_ID, &id, 1)) return false;
  if (id != BMP280_CHIP_ID && id != BME280_CHIP_ID) return false;

  i2cWriteReg(BMP_ADDR, BMP_REG_RESET, 0xB6);
  delay(5);

  // Wait until calibration data is copied from NVM
  for (uint8_t i = 0; i < 10; i++) {
    uint8_t st = 0;
    if (i2cReadRegs(BMP_ADDR, BMP_REG_STATUS, &st, 1) && !(st & 0x01)) break;
    delay(2);
  }

  // Filter off, sensor sleeps between forced measurements
  if (!readCalibration() || !i2cWriteReg(BMP_ADDR, BMP_REG_CONFIG, 0x00)) return false;
  online_ = true;
  return true;
}

bool BmpSensor::readCalibration() {
  uint8_t c[24];
  if (!i2cReadRegs(BMP_ADDR, BMP_REG_CALIB, c, 24)) return false;

  // Little-endian words, see BMP280 datasheet table 17
  digT1_ = le16(c, 0);
  digT2_ = (int16_t)le16(c, 2);
  digT3_ = (int16_t)le16(c, 4);
  digP1_ = le16(c, 6);
  digP2_ = (int16_t)le16(c, 8);
  digP3_ = (int16_t)le16(c, 10);
  digP4_ = (int16_t)le16(c, 12);
  digP5_ = (int16_t)le16(c, 14);
  digP6_ = (int16_t)le16(c, 16);
  digP7_ = (int16_t)le16(c, 18);
  digP8_ = (int16_t)le16(c, 20);
  digP9_ = (int16_t)le16(c, 22);

  // Blank or corrupt NVM is a common cause of garbage readings
  return digT1_ != 0 && digT1_ != 0xFFFF && digP1_ != 0 && digP1_ != 0xFFFF;
}

// Bosch 32-bit integer compensation, result in 0.01 C
int32_t BmpSensor::compensateT(int32_t adcT) {
  int32_t var1 = (((adcT >> 3) - ((int32_t)digT1_ << 1)) * (int32_t)digT2_) >> 11;
  int32_t d = (adcT >> 4) - (int32_t)digT1_;
  int32_t var2 = (((d * d) >> 12) * (int32_t)digT3_) >> 14;
  tFine_ = var1 + var2;
  return (tFine_ * 5 + 128) >> 8;
}

// Bosch 32-bit integer compensation, result in Pa, needs tFine_ from compensateT
uint32_t BmpSensor::compensateP(int32_t adcP) const {
  int32_t var1 = (tFine_ >> 1) - 64000L;
  int32_t var2 = (((var1 >> 2) * (var1 >> 2)) >> 11) * (int32_t)digP6_;
  var2 += (var1 * (int32_t)digP5_) << 1;
  var2 = (var2 >> 2) + ((int32_t)digP4_ << 16);
  var1 = ((((int32_t)digP3_ * (((var1 >> 2) * (var1 >> 2)) >> 13)) >> 3) +
          (((int32_t)digP2_ * var1) >> 1)) >> 18;
  var1 = ((32768L + var1) * (int32_t)digP1_) >> 15;
  if (var1 == 0) return 0;

  uint32_t p = ((uint32_t)(1048576L - adcP) - (var2 >> 12)) * 3125UL;
  if (p < 0x80000000UL) p = (p << 1) / (uint32_t)var1;
  else p = (p / (uint32_t)var1) * 2;

  var1 = ((int32_t)digP9_ * (int32_t)(((p >> 3) * (p >> 3)) >> 13)) >> 12;
  var2 = ((int32_t)(p >> 2) * (int32_t)digP8_) >> 13;
  return (uint32_t)((int32_t)p + ((var1 + var2 + digP7_) >> 4));
}

bool BmpSensor::readRaw(int32_t &t, int32_t &p) {
  if (!online_) return false;
  if (!i2cWriteReg(BMP_ADDR, BMP_REG_CTRL_MEAS, BMP_CTRL_FORCED)) return false;

  // Max conversion time for these settings is about 43 ms
  delay(44);
  uint8_t st = 0x08;
  for (uint8_t i = 0; i < 10 && (st & 0x08); i++) {
    if (!i2cReadRegs(BMP_ADDR, BMP_REG_STATUS, &st, 1)) return false;
    if (st & 0x08) delay(2);
  }
  if (st & 0x08) return false;

  uint8_t d[6];
  if (!i2cReadRegs(BMP_ADDR, BMP_REG_DATA, d, 6)) return false;
  int32_t adcP = ((int32_t)d[0] << 12) | ((int32_t)d[1] << 4) | (d[2] >> 4);
  int32_t adcT = ((int32_t)d[3] << 12) | ((int32_t)d[4] << 4) | (d[5] >> 4);

  // Reset value means no conversion actually happened
  if (adcT == BMP_ADC_SKIPPED || adcP == BMP_ADC_SKIPPED) return false;

  t = compensateT(adcT);
  p = (int32_t)compensateP(adcP);
  return t > T_MIN && t < T_MAX && p > P_MIN_PA && p < P_MAX_PA;
}

// Extra checks since this BMP280 has given bad values before
bool BmpSensor::plausible(int32_t t, int32_t p, int32_t refTemp, int32_t bias) {
  // A frozen output means the sensor stopped converting
  if (p == lastRawP_) {
    if (stuckCount_ < 255) stuckCount_++;
  } else {
    stuckCount_ = 0;
  }
  lastRawP_ = p;
  if (stuckCount_ >= STUCK_LIMIT) return false;

  // Pressure compensation depends on BMP temperature, so it must agree with AHT10
  if (refTemp != NO_DATA && labs(t - bias - refTemp) > MAX_SENSOR_DT) return false;

  // Reject sudden pressure jumps unless repeated readings confirm them
  if (lastGoodP_ != 0 && labs(p - lastGoodP_) > MAX_P_STEP_PA) {
    if (pCandidate_ != 0 && labs(p - pCandidate_) < P_CONFIRM_BAND_PA) {
      pConfirm_++;
    } else {
      pCandidate_ = p;
      pConfirm_ = 1;
    }
    if (pConfirm_ < P_CONFIRM_COUNT) return false;
  }

  pCandidate_ = 0;
  pConfirm_ = 0;
  lastGoodP_ = p;
  return true;
}

bool BmpSensor::read(int32_t &t, int32_t &p, int32_t refTemp, int32_t bias) {
  bool ok = readRaw(t, p) && plausible(t, p, refTemp, bias);
  if (needsReinit(ok)) {
    Serial.println(F("Re-initialising BMP280"));
    begin();
    failCount_ = 1;  // stay flagged until a good reading
  }
  return ok;
}
