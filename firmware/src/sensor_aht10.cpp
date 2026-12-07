#include "sensor_aht10.h"

#include <Wire.h>

namespace {

constexpr uint8_t AHT10_ADDR = 0x38;
constexpr int8_t AHT10_SDA = 1;
constexpr int8_t AHT10_SCL = 2;
constexpr uint8_t CALIBRATED_MASK = 0x18;

bool readStatus(uint8_t& status) {
  Wire.beginTransmission(AHT10_ADDR);
  if (Wire.write(0x71) != 1 || Wire.endTransmission() != 0) {
    return false;
  }
  if (Wire.requestFrom(AHT10_ADDR, 1u) != 1) {
    return false;
  }
  status = Wire.read();
  return true;
}

// AHT10 用 0xE1 校准，AHT20 用 0xBE；未校准时两种都试一遍。
bool ensureCalibrated() {
  uint8_t status = 0;
  if (!readStatus(status)) {
    return false;
  }
  if ((status & CALIBRATED_MASK) == CALIBRATED_MASK) {
    return true;
  }
  static const uint8_t kInitCommands[][3] = {
      {0xE1, 0x08, 0x00},  // AHT10
      {0xBE, 0x08, 0x00},  // AHT20
  };
  for (const auto& command : kInitCommands) {
    Wire.beginTransmission(AHT10_ADDR);
    Wire.write(command, 3);
    Wire.endTransmission();
    delay(20);
    if (!readStatus(status)) {
      return false;
    }
    if ((status & CALIBRATED_MASK) == CALIBRATED_MASK) {
      return true;
    }
  }
  return false;
}

}  // namespace

bool aht10Begin() {
  Wire.begin(AHT10_SDA, AHT10_SCL);
  delay(100);
  bool ok = ensureCalibrated();
  Serial.printf("aht10: %s\n", ok ? "ready" : "not detected");
  return ok;
}

bool aht10Read(IndoorData& out) {
  if (!ensureCalibrated()) {
    return false;
  }

  Wire.beginTransmission(AHT10_ADDR);
  Wire.write(0xAC);  // 触发测量
  Wire.write(0x33);
  Wire.write(0x00);
  if (Wire.endTransmission() != 0) {
    return false;
  }
  delay(80);

  if (Wire.requestFrom(AHT10_ADDR, 7u) != 7) {
    return false;
  }
  uint8_t data[7];
  for (uint8_t i = 0; i < 7; i++) {
    data[i] = Wire.read();
  }
  if (data[0] & 0x80) {  // 忙
    return false;
  }

  uint32_t humidityRaw =
      ((uint32_t)data[1] << 12) | ((uint32_t)data[2] << 4) | (data[3] >> 4);
  uint32_t temperatureRaw =
      ((uint32_t)(data[3] & 0x0F) << 16) | ((uint32_t)data[4] << 8) | data[5];

  out.humidity = (float)humidityRaw * 100.0f / 1048576.0f;
  out.temperature = (float)temperatureRaw * 200.0f / 1048576.0f - 50.0f;
  out.valid = out.humidity <= 100.0f && out.temperature > -40.0f &&
              out.temperature < 85.0f;
  return out.valid;
}
