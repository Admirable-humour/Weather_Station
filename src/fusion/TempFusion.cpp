#include "TempFusion.h"
#include "../config/Config.h"

// True when innovation y is too large for the current uncertainty plus noise r
bool TempFusion::outsideGate(int32_t y, int32_t r) const {
  if (y > 20000 || y < -20000) return true;  // also keeps y*y inside 32 bits
  return y * y > KF_GATE_SIGMA_SQ * (p_ + r);
}

// Kalman correction, the first call seeds the filter
void TempFusion::correct(int32_t z, int32_t r) {
  if (!ready_) {
    x_ = z;
    p_ = r;
    ready_ = true;
    return;
  }
  int32_t s = p_ + r;

  // x += K*y and p = (1-K)*p with K = p/s
  x_ += divRound((z - x_) * p_, s);
  p_ = divRound(p_ * r, s);
}

void TempFusion::update(bool ahtOk, int32_t tAht, bool bmpOk, int32_t tBmp) {
  bool useBmp = bmpOk && (biasReady_ || !ahtOk);
  int32_t zBmp = tBmp - bias_;
  bool ahtUsed = false;
  bool bmpUsed = false;

  // Predict step: uncertainty grows between samples
  if (ready_) p_ = min(p_ + KF_Q, KF_P_MAX);

  if (ahtOk) {
    bool accept = true;
    if (ready_ && outsideGate(tAht - x_, KF_R_AHT)) {
      // A real change shows on both sensors in the same direction
      int32_t yA = tAht - x_;
      int32_t yB = zBmp - x_;
      bool sameWay = (yA > 0) == (yB > 0) && 2 * labs(yB) > labs(yA);
      if (!useBmp || sameWay || ++ahtRejects_ >= KF_MAX_REJECTS) {
        p_ = KF_P_MAX;  // forget the old level so the estimate moves at once
      } else {
        accept = false;  // lone AHT10 spike
      }
    }
    if (accept) {
      correct(tAht, KF_R_AHT);
      ahtRejects_ = 0;
      ahtUsed = true;
    }
  }

  if (useBmp) {
    bool jump = ready_ && outsideGate(zBmp - x_, KF_R_BMP);
    if (jump && !ahtOk) p_ = KF_P_MAX;  // BMP280 alone, so trust its change
    if (!jump || !ahtOk) {
      correct(zBmp, KF_R_BMP);
      bmpUsed = true;
    }
  }

  // Learn the BMP280 offset only from readings that passed the checks above
  if (ahtUsed && bmpOk) {
    int32_t d = tBmp - tAht;
    if (!biasReady_ || bmpRejects_ >= KF_MAX_REJECTS) {
      bias_ = d;  // first estimate, or relearn after the offset shifted
    } else if (bmpUsed) {
      bias_ += divRound(d - bias_, BIAS_DIV);
    }
    bias_ = constrain(bias_, -MAX_BIAS, MAX_BIAS);
    biasReady_ = true;
  }
  if (useBmp && ahtOk) bmpRejects_ = bmpUsed ? 0 : min(bmpRejects_ + 1, 255);

  // Error floor: AHT10 calibration, or BMP280's own when no offset was learned
  if (ahtUsed || biasReady_) sysVar_ = TEMP_SYS_VAR;
  else if (bmpUsed) sysVar_ = KF_R_BMP_RAW;

  if (ahtUsed || bmpUsed) {
    staleSamples_ = 0;
  } else if (staleSamples_ < 255) {
    staleSamples_++;
  }
}

bool TempFusion::valid() const {
  return ready_ && staleSamples_ < MAX_STALE_SAMPLES;
}
