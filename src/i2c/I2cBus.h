// Thin wrappers around Wire that report bus errors
#pragma once

#include <Arduino.h>

bool i2cWrite(uint8_t addr, const uint8_t *data, uint8_t len);
bool i2cRead(uint8_t addr, uint8_t *buf, uint8_t len);
bool i2cWriteReg(uint8_t addr, uint8_t reg, uint8_t val);
bool i2cReadRegs(uint8_t addr, uint8_t reg, uint8_t *buf, uint8_t len);
