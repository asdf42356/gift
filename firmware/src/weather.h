#pragma once

#include <Arduino.h>
#include <time.h>

struct HourlyForecast {
  uint8_t hour = 0;
  int16_t temp = 0;
  uint8_t rain = 0;
};

struct DailyForecast {
  uint8_t weekday = 0;  // 0 = Sunday .. 6 = Saturday
  int16_t code = -1;
  int16_t hi = 0;
  int16_t lo = 0;
  uint8_t rain = 0;
};

struct WeatherData {
  String city = "未知";
  String description = "--";
  float temperature = NAN;
  float apparent = NAN;
  float humidity = NAN;
  float windSpeed = NAN;
  float precipitation = NAN;
  float tempMax = NAN;
  float tempMin = NAN;
  int code = -1;
  bool located = false;
  time_t updated = 0;

  // Extended fields for the dashboard layout.
  float windGust = NAN;
  float pressure = NAN;
  float uvIndex = NAN;
  int windDirection = 0;
  bool isDay = true;
  int sunriseMin = -1;  // minutes since local midnight
  int sunsetMin = -1;
  int todayRain = 0;    // max precipitation probability today
  int aqi = -1;
  bool aqiValid = false;

  HourlyForecast hourly[12];
  uint8_t hourlyCount = 0;

  DailyForecast daily[3];
  uint8_t dailyCount = 0;
};

// 先 IP 定位，再向 Open-Meteo 请求当前天气和今日高低温。
bool weatherFetch(WeatherData& out);

String weatherDescriptionZh(int code);
