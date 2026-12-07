#pragma once

#include <Arduino.h>

// AHT10/AHT20 温湿度传感器，I²C 地址 0x38。
// 引脚见 hardware/pinout/v0.1-pin-map.md：SDA=GPIO1，SCL=GPIO2。
struct IndoorData {
  float temperature = NAN;
  float humidity = NAN;
  bool valid = false;
};

bool aht10Begin();
bool aht10Read(IndoorData& out);
