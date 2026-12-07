#include "weather_view.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

namespace {

constexpr float kPi = 3.14159265f;

// Open Iconic weather glyphs, as encoded by U8g2.
constexpr uint16_t GLYPH_CLOUD = 0x40;
constexpr uint16_t GLYPH_PARTLY_CLOUDY = 0x41;
constexpr uint16_t GLYPH_MOON = 0x42;
constexpr uint16_t GLYPH_RAIN = 0x43;
constexpr uint16_t GLYPH_STAR = 0x44;
constexpr uint16_t GLYPH_SUN = 0x45;

struct TempText {
  char number[12];
  int16_t numberWidth;
  int16_t totalWidth;
};

void textAt(WeatherCanvas& canvas, int16_t x, int16_t y, const char* text,
            UiFont font, UiColor color) {
  canvas.text(x, y, text, font, color);
}

void textRight(WeatherCanvas& canvas, int16_t right, int16_t y,
               const char* text, UiFont font, UiColor color) {
  canvas.text(right - canvas.textWidth(text, font), y, text, font, color);
}

void textCenter(WeatherCanvas& canvas, int16_t cx, int16_t y,
                const char* text, UiFont font, UiColor color) {
  canvas.text(cx - canvas.textWidth(text, font) / 2, y, text, font, color);
}

TempText measureTemp(WeatherCanvas& canvas, int temperature, UiFont font,
                     int16_t gap, int16_t radius) {
  TempText result;
  snprintf(result.number, sizeof(result.number), "%d", temperature);
  result.numberWidth = canvas.textWidth(result.number, font);
  result.totalWidth = result.numberWidth + gap + radius * 2;
  return result;
}

// Draws a number followed by a hand-drawn degree circle. The fub fonts do not
// contain U+00B0, so the circle keeps big temperatures consistent everywhere.
int16_t drawTemp(WeatherCanvas& canvas, int16_t x, int16_t baseline,
                 int temperature, UiFont font, UiColor color, int16_t gap,
                 int16_t radius, int16_t degreeY) {
  TempText part = measureTemp(canvas, temperature, font, gap, radius);
  canvas.text(x, baseline, part.number, font, color);
  canvas.drawCircle(x + part.numberWidth + gap + radius, baseline - degreeY,
                    radius, color);
  return part.totalWidth;
}

void drawTempRange(WeatherCanvas& canvas, int16_t x, int16_t baseline,
                   int high, int low, UiFont font, UiColor color,
                   int16_t gap, int16_t radius, int16_t degreeY) {
  int16_t highWidth = drawTemp(canvas, x, baseline, high, font, color, gap,
                               radius, degreeY);
  int16_t slashWidth = canvas.textWidth("/", font);
  canvas.text(x + highWidth + 3, baseline, "/", font, color);
  drawTemp(canvas, x + highWidth + 3 + slashWidth + 3, baseline, low, font,
           color, gap, radius, degreeY);
}

const char* windDirectionZh(int degrees) {
  static const char* names[] = {"北", "东北", "东", "东南",
                                "南", "西南", "西", "西北"};
  int sector = ((degrees % 360 + 360) % 360 + 22) / 45;
  return names[sector % 8];
}

const char* aqiGrade(int aqi) {
  if (aqi <= 50) return "优";
  if (aqi <= 100) return "良";
  if (aqi <= 150) return "轻";
  if (aqi <= 200) return "中";
  if (aqi <= 300) return "重";
  return "严";
}

const char* weekdayZh(uint8_t weekday) {
  static const char* names[] = {"周日", "周一", "周二", "周三",
                                "周四", "周五", "周六"};
  return names[weekday % 7];
}

void drawStar(WeatherCanvas& canvas, int16_t cx, int16_t cy, int16_t radius,
              UiColor color) {
  canvas.drawLine(cx - radius, cy, cx + radius, cy, color);
  canvas.drawLine(cx, cy - radius, cx, cy + radius, color);
  canvas.drawLine(cx - radius + 2, cy - radius + 2, cx + radius - 2,
                  cy + radius - 2, color);
  canvas.drawLine(cx - radius + 2, cy + radius - 2, cx + radius - 2,
                  cy - radius + 2, color);
}

void drawSnowflake(WeatherCanvas& canvas, int16_t cx, int16_t cy,
                   int16_t radius, UiColor color) {
  for (int i = 0; i < 3; i++) {
    float angle = i * kPi / 3.0f;
    int16_t dx = (int16_t)lroundf(cosf(angle) * radius);
    int16_t dy = (int16_t)lroundf(sinf(angle) * radius);
    canvas.drawLine(cx - dx, cy - dy, cx + dx, cy + dy, color);
  }
}

// 六臂带枝杈的雪花，单独使用时（如 3 日预报）保证可辨识。
void drawSnowflakeIcon(WeatherCanvas& canvas, int16_t cx, int16_t cy,
                       int16_t radius, UiColor color) {
  for (int i = 0; i < 6; i++) {
    float angle = i * kPi / 3.0f;
    float ca = cosf(angle);
    float sa = sinf(angle);
    int16_t ex = cx + (int16_t)lroundf(ca * radius);
    int16_t ey = cy + (int16_t)lroundf(sa * radius);
    canvas.drawLine(cx, cy, ex, ey, color);
    float branch = radius * 0.38f;
    float base = radius * 0.62f;
    int16_t bx = cx + (int16_t)lroundf(ca * base);
    int16_t by = cy + (int16_t)lroundf(sa * base);
    for (int side = -1; side <= 1; side += 2) {
      float branchAngle = angle + side * kPi / 3.0f;
      canvas.drawLine(bx, by,
                      bx + (int16_t)lroundf(cosf(branchAngle) * branch),
                      by + (int16_t)lroundf(sinf(branchAngle) * branch),
                      color);
    }
  }
}

void drawBolt(WeatherCanvas& canvas, int16_t x, int16_t y) {
  canvas.drawLine(x + 6, y, x - 2, y + 11, UI_RED);
  canvas.drawLine(x - 2, y + 11, x + 3, y + 11, UI_RED);
  canvas.drawLine(x + 3, y + 11, x - 4, y + 22, UI_RED);
}

void drawSunGlyph(WeatherCanvas& canvas, int16_t x, int16_t yTop, UiFont font,
                  int16_t size) {
  canvas.glyph(x, yTop + size, GLYPH_SUN, font, UI_BLACK);
  canvas.fillCircle(x + size / 2, yTop + size / 2, size >= 48 ? 5 : 3,
                    UI_RED);
}

void drawDrop(WeatherCanvas& canvas, int16_t cx, int16_t cy) {
  canvas.fillCircle(cx, cy, 2, UI_RED);
  canvas.drawLine(cx - 1, cy - 2, cx, cy - 5, UI_RED);
  canvas.drawLine(cx + 1, cy - 2, cx, cy - 5, UI_RED);
}

void drawRainProbability(WeatherCanvas& canvas, int16_t x, int16_t baseline,
                         int rain, UiFont font) {
  int16_t textX = x;
  if (rain >= 50) {
    drawDrop(canvas, x + 3, baseline - 4);
    textX += 9;
  }
  char buf[20];
  snprintf(buf, sizeof(buf), "降水%d%%", rain);
  canvas.text(textX, baseline, buf, font, UI_BLACK);
}

void drawHeroIcon(WeatherCanvas& canvas, const WeatherView& view) {
  const int16_t x = 12;
  const int16_t y = 54;
  const int16_t size = 48;
  int code = view.code;

  if (code == 0) {
    if (view.isDay) {
      drawSunGlyph(canvas, x, y, UI_FONT_ICON_48, size);
    } else {
      canvas.glyph(x, y + size, GLYPH_MOON, UI_FONT_ICON_48, UI_BLACK);
      drawStar(canvas, x + 39, y + 9, 4, UI_BLACK);
    }
  } else if (code == 1 || code == 2) {
    canvas.glyph(x + 2, y + 4 + size, GLYPH_PARTLY_CLOUDY, UI_FONT_ICON_48,
                 UI_BLACK);
  } else if (code == 3) {
    canvas.glyph(x + 2, y + 8 + size, GLYPH_CLOUD, UI_FONT_ICON_48, UI_BLACK);
  } else if (code == 45 || code == 48) {
    canvas.glyph(x + 2, y + 6 + size, GLYPH_CLOUD, UI_FONT_ICON_48, UI_BLACK);
    for (int i = 0; i < 3; i++) {
      canvas.drawLine(x + 14, y + 40 + i * 5, x + 46, y + 40 + i * 5,
                      UI_BLACK);
    }
  } else if ((code >= 51 && code <= 67) || (code >= 80 && code <= 82)) {
    canvas.glyph(x + 2, y + 4 + size, GLYPH_RAIN, UI_FONT_ICON_48, UI_BLACK);
  } else if ((code >= 71 && code <= 77) || code == 85 || code == 86) {
    canvas.glyph(x + 2, y + 2 + size, GLYPH_CLOUD, UI_FONT_ICON_48, UI_BLACK);
    drawSnowflakeIcon(canvas, x + 15, y + 50, 5, UI_BLACK);
    drawSnowflakeIcon(canvas, x + 28, y + 53, 6, UI_BLACK);
    drawSnowflakeIcon(canvas, x + 40, y + 50, 5, UI_BLACK);
  } else if (code >= 95) {
    canvas.glyph(x + 2, y + 6 + size, GLYPH_CLOUD, UI_FONT_ICON_48, UI_BLACK);
    drawBolt(canvas, x + 26, y + 34);
    if (code >= 96) {
      canvas.fillCircle(x + 40, y + 38, 3, UI_BLACK);
      canvas.fillCircle(x + 45, y + 47, 2, UI_BLACK);
      canvas.fillCircle(x + 35, y + 49, 2, UI_BLACK);
    }
  } else {
    canvas.glyph(x + 2, y + 8 + size, GLYPH_CLOUD, UI_FONT_ICON_48, UI_BLACK);
  }
}

void drawForecastIcon(WeatherCanvas& canvas, int code, int16_t x, int16_t y) {
  const int16_t size = 32;

  if (code == 0) {
    drawSunGlyph(canvas, x, y, UI_FONT_ICON_32, size);
  } else if (code == 1 || code == 2) {
    canvas.glyph(x, y + size, GLYPH_PARTLY_CLOUDY, UI_FONT_ICON_32, UI_BLACK);
  } else if (code == 3) {
    canvas.glyph(x, y + size, GLYPH_CLOUD, UI_FONT_ICON_32, UI_BLACK);
  } else if (code == 45 || code == 48) {
    canvas.drawLine(x + 5, y + 7, x + 27, y + 7, UI_BLACK);
    canvas.drawLine(x + 2, y + 15, x + 30, y + 15, UI_BLACK);
    canvas.drawLine(x + 7, y + 23, x + 25, y + 23, UI_BLACK);
  } else if ((code >= 51 && code <= 67) || (code >= 80 && code <= 82)) {
    canvas.glyph(x, y + size, GLYPH_RAIN, UI_FONT_ICON_32, UI_BLACK);
  } else if ((code >= 71 && code <= 77) || code == 85 || code == 86) {
    drawSnowflakeIcon(canvas, x + 16, y + 16, 10, UI_BLACK);
  } else if (code >= 95) {
    canvas.glyph(x, y + size, GLYPH_CLOUD, UI_FONT_ICON_32, UI_BLACK);
    drawBolt(canvas, x + 15, y + 15);
    if (code >= 96) {
      canvas.fillCircle(x + 25, y + 23, 2, UI_BLACK);
      canvas.fillCircle(x + 29, y + 28, 1, UI_BLACK);
      canvas.fillCircle(x + 22, y + 29, 1, UI_BLACK);
    }
  } else {
    canvas.glyph(x, y + size, GLYPH_CLOUD, UI_FONT_ICON_32, UI_BLACK);
  }
}

void drawSunArc(WeatherCanvas& canvas, const WeatherView& view) {
  const int16_t cx = 321;
  const int16_t cy = 86;
  const int16_t radius = 44;
  const int segments = 24;

  int16_t px = cx - radius;
  int16_t py = cy;
  for (int i = 1; i <= segments; i++) {
    float angle = kPi - (kPi * i) / segments;
    int16_t qx = cx + (int16_t)lroundf(cosf(angle) * radius);
    int16_t qy = cy - (int16_t)lroundf(sinf(angle) * radius);
    canvas.drawLine(px, py, qx, qy, UI_BLACK);
    px = qx;
    py = qy;
  }
  canvas.drawLine(cx - radius, cy, cx + radius, cy, UI_BLACK);

  if (view.stale) {
    textCenter(canvas, cx, 72, "缓存", UI_FONT_SMALL, UI_BLACK);
  } else if (!view.isDay) {
    canvas.glyph(cx - 8, 60, GLYPH_MOON, UI_FONT_ICON_16, UI_BLACK);
  } else if (view.sunriseMin >= 0 && view.sunsetMin > view.sunriseMin &&
             view.nowMin >= view.sunriseMin &&
             view.nowMin <= view.sunsetMin) {
    float fraction = (float)(view.nowMin - view.sunriseMin) /
                     (float)(view.sunsetMin - view.sunriseMin);
    float angle = kPi - kPi * fraction;
    int16_t mx = cx + (int16_t)lroundf(cosf(angle) * radius);
    int16_t my = cy - (int16_t)lroundf(sinf(angle) * radius);
    canvas.fillCircle(mx, my, 3, UI_RED);
    canvas.drawCircle(mx, my, 5, UI_RED);
  }

  char sunrise[24];
  char sunset[24];
  snprintf(sunrise, sizeof(sunrise), "日出 %s", view.sunrise);
  snprintf(sunset, sizeof(sunset), "日落 %s", view.sunset);
  canvas.text(256, 104, sunrise, UI_FONT_SMALL, UI_BLACK);
  textRight(canvas, 384, 104, sunset, UI_FONT_SMALL, UI_BLACK);
}

void drawMetrics(WeatherCanvas& canvas, const WeatherView& view) {
  char buf[40];

  snprintf(buf, sizeof(buf), "湿度 %d%%", view.humidity);
  canvas.text(256, 124, buf, UI_FONT_SMALL, UI_BLACK);

  snprintf(buf, sizeof(buf), "风%s%d级", windDirectionZh(view.windDirection),
           view.windLevel);
  canvas.text(316, 124, buf, UI_FONT_SMALL, UI_BLACK);

  drawRainProbability(canvas, 256, 146, view.todayRain, UI_FONT_SMALL);

  if (view.aqiValid) {
    snprintf(buf, sizeof(buf), "空气%d%s", view.aqi, aqiGrade(view.aqi));
    int16_t textX = 316;
    if (view.aqi > 100) {
      canvas.fillCircle(319, 142, 2, UI_RED);
      textX += 8;
    }
    canvas.text(textX, 146, buf, UI_FONT_SMALL, UI_BLACK);
  } else {
    canvas.text(316, 146, "空气 --", UI_FONT_SMALL, UI_BLACK);
  }
}

void drawHeader(WeatherCanvas& canvas, const WeatherView& view) {
  canvas.text(12, 27, view.city, UI_FONT_BODY, UI_BLACK);
  textRight(canvas, 388, 25, view.date, UI_FONT_SMALL, UI_BLACK);
}

void drawHero(WeatherCanvas& canvas, const WeatherView& view) {
  drawHeroIcon(canvas, view);

  drawTemp(canvas, 88, 106, view.temp, UI_FONT_TEMP_BIG, UI_BLACK, 4, 4, 32);
  canvas.text(88, 130, view.description, UI_FONT_BODY, UI_BLACK);

  char detail[64];
  snprintf(detail, sizeof(detail), "体感 %d°   高%d° 低%d°", view.feels,
           view.hi, view.lo);
  canvas.text(88, 146, detail, UI_FONT_SMALL, UI_BLACK);

  canvas.drawLine(252, 44, 252, 150, UI_BLACK);
  drawSunArc(canvas, view);
  drawMetrics(canvas, view);
}

void drawForecast(WeatherCanvas& canvas, const WeatherView& view) {
  const int16_t columns[3] = {14, 138, 262};

  for (uint8_t i = 0; i < view.dailyCount && i < 3; i++) {
    const DailyView& day = view.daily[i];
    const char* label = (i == 0) ? "明日" : (i == 1) ? "后天" : weekdayZh(day.weekday);
    canvas.text(columns[i], 168, label, UI_FONT_LABEL, UI_BLACK);
    drawForecastIcon(canvas, day.code, columns[i], 172);

    drawTempRange(canvas, columns[i] + 40, 190, day.hi, day.lo,
                  UI_FONT_TEMP_MED, UI_BLACK, 2, 2, 11);

    drawRainProbability(canvas, columns[i] + 40, 206, day.rain, UI_FONT_SMALL);
  }

  if (view.dailyCount >= 2) {
    canvas.drawLine(132, 158, 132, 208, UI_BLACK);
  }
  if (view.dailyCount >= 3) {
    canvas.drawLine(256, 158, 256, 208, UI_BLACK);
  }
}

void drawHourly(WeatherCanvas& canvas, const WeatherView& view) {
  canvas.text(12, 224, "未来 12 小时", UI_FONT_SMALL, UI_BLACK);

  canvas.drawLine(306, 220, 316, 220, UI_BLACK);
  textRight(canvas, 344, 224, "气温", UI_FONT_SMALL, UI_BLACK);
  canvas.fillRect(352, 216, 8, 8, UI_RED);
  textRight(canvas, 388, 224, "降水", UI_FONT_SMALL, UI_BLACK);

  if (view.hourlyCount < 2) {
    textCenter(canvas, 200, 252, "暂无小时数据", UI_FONT_SMALL, UI_BLACK);
    return;
  }

  const int16_t left = 26;
  const int16_t right = 376;
  const int16_t top = 244;
  const int16_t bottom = 262;
  const int count = view.hourlyCount;

  int16_t minTemp = view.hourly[0].temp;
  int16_t maxTemp = view.hourly[0].temp;
  for (int i = 1; i < count; i++) {
    if (view.hourly[i].temp < minTemp) minTemp = view.hourly[i].temp;
    if (view.hourly[i].temp > maxTemp) maxTemp = view.hourly[i].temp;
  }
  if (maxTemp - minTemp < 2) {
    minTemp -= 1;
    maxTemp += 1;
  }

  float stepX = (float)(right - left) / (float)(count - 1);
  float scaleY = (float)(bottom - top) / (float)(maxTemp - minTemp);

  auto xFor = [&](int index) -> int16_t {
    return (int16_t)lroundf(left + stepX * index);
  };
  auto yFor = [&](int temp) -> int16_t {
    return (int16_t)lroundf(bottom - (temp - minTemp) * scaleY);
  };

  const int barRange = bottom - top - 6;
  for (int i = 0; i < count; i++) {
    if (view.hourly[i].rain == 0) continue;
    int height = (int)view.hourly[i].rain * barRange / 100;
    if (height < 2) height = 2;
    canvas.fillRect(xFor(i) - 2, bottom - 2 - height, 5, height, UI_RED);
  }

  int16_t previousX = xFor(0);
  int16_t previousY = yFor(view.hourly[0].temp);
  canvas.fillCircle(previousX, previousY, 1, UI_BLACK);
  for (int i = 1; i < count; i++) {
    int16_t x = xFor(i);
    int16_t y = yFor(view.hourly[i].temp);
    canvas.drawLine(previousX, previousY, x, y, UI_BLACK);
    canvas.fillCircle(x, y, 1, UI_BLACK);
    previousX = x;
    previousY = y;
  }

  char label[8];
  for (int i = 0; i < count; i++) {
    snprintf(label, sizeof(label), "%d", view.hourly[i].temp);
    int16_t baseline = yFor(view.hourly[i].temp) - 4;
    if (baseline < 240) baseline = 240;
    int16_t labelWidth = canvas.textWidth(label, UI_FONT_NUM_SMALL);
    int16_t labelX = xFor(i) - labelWidth / 2;
    canvas.fillRect(labelX - 1, baseline - 12, labelWidth + 2, 12, UI_WHITE);
    canvas.text(labelX, baseline, label, UI_FONT_NUM_SMALL, UI_BLACK);
  }

  int indices[5] = {0, count / 4, count / 2, (count * 3) / 4, count - 1};
  for (int k = 0; k < 5; k++) {
    if (k > 0 && indices[k] == indices[k - 1]) continue;
    int index = indices[k];
    char timeLabel[8];
    if (index == 0) {
      if (view.stale) {
        snprintf(timeLabel, sizeof(timeLabel), "%02d:00",
                 view.hourly[index].hour);
        canvas.text(xFor(index), 276, timeLabel, UI_FONT_SMALL, UI_BLACK);
      } else {
        snprintf(timeLabel, sizeof(timeLabel), "现在");
        canvas.text(xFor(index), 276, timeLabel, UI_FONT_SMALL, UI_BLACK);
      }
    } else if (index == count - 1) {
      snprintf(timeLabel, sizeof(timeLabel), "%02d:00", view.hourly[index].hour);
      textRight(canvas, 388, 276, timeLabel, UI_FONT_SMALL, UI_BLACK);
    } else {
      snprintf(timeLabel, sizeof(timeLabel), "%02d:00", view.hourly[index].hour);
      textCenter(canvas, xFor(index), 276, timeLabel, UI_FONT_SMALL, UI_BLACK);
    }
  }
}

void drawFooter(WeatherCanvas& canvas, const WeatherView& view) {
  char left[64];
  if (view.updated[0] == '\0') {
    snprintf(left, sizeof(left), "等待联网更新");
  } else if (view.stale) {
    // 缓存态不加数据源，避免和室内数据挤在一行
    snprintf(left, sizeof(left), "缓存 · 更新 %s", view.updated);
  } else {
    snprintf(left, sizeof(left), "更新 %s · %s", view.updated,
             view.source[0] != '\0' ? view.source : "Open-Meteo");
  }
  canvas.text(12, 295, left, UI_FONT_SMALL, UI_BLACK);

  if (view.indoorValid) {
    char indoor[24];
    snprintf(indoor, sizeof(indoor), "室内 %d° %d%%", view.indoorTemp,
             view.indoorHumidity);
    textCenter(canvas, 200, 295, indoor, UI_FONT_SMALL, UI_BLACK);
  }

  char right[48];
  snprintf(right, sizeof(right), "紫外线 %d · 气压 %d", view.uv, view.pressure);
  textRight(canvas, 388, 295, right, UI_FONT_SMALL, UI_BLACK);
}

}  // namespace

void renderWeatherPage(WeatherCanvas& canvas, const WeatherView& view) {
  canvas.fillScreen(UI_WHITE);

  drawHeader(canvas, view);
  canvas.drawLine(12, 36, 388, 36, UI_BLACK);

  drawHero(canvas, view);
  canvas.drawLine(12, 154, 388, 154, UI_BLACK);

  drawForecast(canvas, view);
  canvas.drawLine(12, 212, 388, 212, UI_BLACK);

  drawHourly(canvas, view);
  canvas.drawLine(12, 280, 388, 280, UI_BLACK);

  drawFooter(canvas, view);
}
