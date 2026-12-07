#pragma once

#include <stdint.h>

// Shared, hardware-independent description of the weather page.
// Both the ESP32 firmware and the PC preview renderer include this file.

enum UiFont {
  UI_FONT_SMALL,      // wqy12
  UI_FONT_LABEL,      // wqy13
  UI_FONT_BODY,       // wqy16
  UI_FONT_TEMP_BIG,   // fub42
  UI_FONT_TEMP_MED,   // fub14
  UI_FONT_NUM_SMALL,  // fub11
  UI_FONT_ICON_16,    // open_iconic_weather_2x
  UI_FONT_ICON_32,    // open_iconic_weather_4x
  UI_FONT_ICON_48,    // open_iconic_weather_6x
};

enum UiColor {
  UI_BLACK = 0,
  UI_RED = 1,
  UI_WHITE = 2,
};

class WeatherCanvas {
 public:
  virtual ~WeatherCanvas() {}
  virtual void fillScreen(UiColor color) = 0;
  virtual void drawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1,
                        UiColor color) = 0;
  virtual void drawRect(int16_t x, int16_t y, int16_t w, int16_t h,
                        UiColor color) = 0;
  virtual void fillRect(int16_t x, int16_t y, int16_t w, int16_t h,
                        UiColor color) = 0;
  virtual void drawCircle(int16_t x, int16_t y, int16_t r, UiColor color) = 0;
  virtual void fillCircle(int16_t x, int16_t y, int16_t r, UiColor color) = 0;
  virtual void text(int16_t x, int16_t baselineY, const char* utf8,
                    UiFont font, UiColor color) = 0;
  virtual int16_t textWidth(const char* utf8, UiFont font) = 0;
  virtual void glyph(int16_t x, int16_t baselineY, uint16_t codepoint,
                     UiFont font, UiColor color) = 0;
};

struct HourlyView {
  uint8_t hour = 0;
  int16_t temp = 0;
  uint8_t rain = 0;
};

struct DailyView {
  uint8_t weekday = 0;  // 0 = Sunday .. 6 = Saturday
  int16_t code = -1;
  int16_t hi = 0;
  int16_t lo = 0;
  uint8_t rain = 0;
};

struct WeatherView {
  char city[24] = {0};
  char date[32] = {0};
  char description[24] = {0};
  char sunrise[8] = {0};
  char sunset[8] = {0};
  char updated[8] = {0};
  char source[24] = {0};

  int16_t temp = 0;
  int16_t feels = 0;
  int16_t hi = 0;
  int16_t lo = 0;

  int16_t humidity = 0;
  int16_t windDirection = 0;  // degrees, wind comes from this direction
  int16_t windLevel = 0;      // Beaufort 0..12
  int16_t todayRain = 0;      // percent
  int16_t uv = 0;
  int16_t pressure = 0;
  int16_t aqi = -1;
  bool aqiValid = false;

  int16_t indoorTemp = 0;
  int16_t indoorHumidity = 0;
  bool indoorValid = false;

  int16_t code = -1;
  bool isDay = true;
  bool stale = false;
  int16_t sunriseMin = -1;
  int16_t sunsetMin = -1;
  int16_t nowMin = 0;

  uint8_t hourlyCount = 0;
  HourlyView hourly[12];

  uint8_t dailyCount = 0;
  DailyView daily[3];
};

// Draws the whole 400x300 weather page. `view.stale` 为 true 时底栏加“缓存”前缀。
void renderWeatherPage(WeatherCanvas& canvas, const WeatherView& view);
