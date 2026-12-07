#pragma once

#include <Arduino.h>

#include "sensor_aht10.h"
#include "token.h"
#include "weather.h"

void uiBegin();
void uiDrawWeather(const WeatherData& data, const char* status,
                   const IndoorData& indoor);
void uiDrawToken(const TokenSnapshot& snapshot, bool bridgeOnline);
void uiDrawMessage(const String& title, const String& detail);
