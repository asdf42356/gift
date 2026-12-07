// Host-side, pixel-accurate preview for the 400x300 weather page.
// It reuses firmware/src/weather_view.cpp and the exact U8g2 fonts used on the
// device, so Chinese text widths and icon placement can be verified without
// hardware.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <string>

#include "u8g2.h"
#include "weather_view.h"

extern const uint8_t u8g2_font_wqy12_t_gb2312[]
    U8G2_FONT_SECTION("u8g2_font_wqy12_t_gb2312");
extern const uint8_t u8g2_font_wqy13_t_gb2312[]
    U8G2_FONT_SECTION("u8g2_font_wqy13_t_gb2312");
extern const uint8_t u8g2_font_wqy16_t_gb2312[]
    U8G2_FONT_SECTION("u8g2_font_wqy16_t_gb2312");
extern const uint8_t u8g2_font_fub11_tn[]
    U8G2_FONT_SECTION("u8g2_font_fub11_tn");
extern const uint8_t u8g2_font_fub14_tn[]
    U8G2_FONT_SECTION("u8g2_font_fub14_tn");
extern const uint8_t u8g2_font_fub42_tn[]
    U8G2_FONT_SECTION("u8g2_font_fub42_tn");
extern const uint8_t u8g2_font_open_iconic_weather_2x_t[]
    U8G2_FONT_SECTION("u8g2_font_open_iconic_weather_2x_t");
extern const uint8_t u8g2_font_open_iconic_weather_4x_t[]
    U8G2_FONT_SECTION("u8g2_font_open_iconic_weather_4x_t");
extern const uint8_t u8g2_font_open_iconic_weather_6x_t[]
    U8G2_FONT_SECTION("u8g2_font_open_iconic_weather_6x_t");

namespace {

constexpr int kWidth = 400;
constexpr int kHeight = 300;
constexpr int kStride = 400;  // bytes per 8-row page

const u8x8_display_info_t kDisplayInfo = {
    /* chip_enable_level = */ 0,
    /* chip_disable_level = */ 1,
    /* post_chip_enable_wait_ns = */ 0,
    /* pre_chip_disable_wait_ns = */ 0,
    /* reset_pulse_width_ms = */ 0,
    /* post_reset_wait_ms = */ 0,
    /* sda_setup_time_ns = */ 0,
    /* sck_pulse_width_ns = */ 0,
    /* sck_clock_hz = */ 8000000UL,
    /* spi_mode = */ 0,
    /* i2c_bus_clock_100kHz = */ 4,
    /* data_setup_time_ns = */ 0,
    /* write_pulse_width_ns = */ 0,
    /* tile_width = */ 50,
    /* tile_height = */ 38,
    /* default_x_offset = */ 0,
    /* flipmode_x_offset = */ 0,
    /* pixel_width = */ 400,
    /* pixel_height = */ 300,
};

struct Layer {
  u8g2_t context;
  uint8_t buffer[400 * 38];
};

void initLayer(Layer& layer) {
  memset(&layer, 0, sizeof(layer));
  u8g2_Setup_null(&layer.context, U8G2_R0, u8x8_byte_empty, u8x8_dummy_cb);
  u8g2_GetU8x8(&layer.context)->display_info = &kDisplayInfo;
  u8g2_SetupBuffer(&layer.context, layer.buffer, 38,
                   u8g2_ll_hvline_vertical_top_lsb, U8G2_R0);
  u8g2_SetFontMode(&layer.context, 1);
  u8g2_SetDrawColor(&layer.context, 1);
  u8g2_ClearBuffer(&layer.context);
}

const uint8_t* fontFor(UiFont font) {
  switch (font) {
    case UI_FONT_SMALL:
      return u8g2_font_wqy12_t_gb2312;
    case UI_FONT_LABEL:
      return u8g2_font_wqy13_t_gb2312;
    case UI_FONT_BODY:
      return u8g2_font_wqy16_t_gb2312;
    case UI_FONT_TEMP_BIG:
      return u8g2_font_fub42_tn;
    case UI_FONT_TEMP_MED:
      return u8g2_font_fub14_tn;
    case UI_FONT_NUM_SMALL:
      return u8g2_font_fub11_tn;
    case UI_FONT_ICON_16:
      return u8g2_font_open_iconic_weather_2x_t;
    case UI_FONT_ICON_32:
      return u8g2_font_open_iconic_weather_4x_t;
    case UI_FONT_ICON_48:
      return u8g2_font_open_iconic_weather_6x_t;
  }
  return u8g2_font_wqy12_t_gb2312;
}

class PreviewCanvas : public WeatherCanvas {
 public:
  PreviewCanvas() {
    initLayer(black_);
    initLayer(red_);
  }

  void fillScreen(UiColor color) override {
    u8g2_ClearBuffer(&black_.context);
    u8g2_ClearBuffer(&red_.context);
    if (color == UI_BLACK) {
      paint(UI_BLACK, [&](u8g2_t* ctx) {
        u8g2_DrawBox(ctx, 0, 0, kWidth, kHeight);
      });
    } else if (color == UI_RED) {
      paint(UI_RED, [&](u8g2_t* ctx) {
        u8g2_DrawBox(ctx, 0, 0, kWidth, kHeight);
      });
    }
  }

  void drawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1,
                UiColor color) override {
    paint(color, [&](u8g2_t* ctx) { u8g2_DrawLine(ctx, x0, y0, x1, y1); });
  }

  void drawRect(int16_t x, int16_t y, int16_t w, int16_t h,
                UiColor color) override {
    paint(color, [&](u8g2_t* ctx) { u8g2_DrawFrame(ctx, x, y, w, h); });
  }

  void fillRect(int16_t x, int16_t y, int16_t w, int16_t h,
                UiColor color) override {
    paint(color, [&](u8g2_t* ctx) { u8g2_DrawBox(ctx, x, y, w, h); });
  }

  void drawCircle(int16_t x, int16_t y, int16_t r, UiColor color) override {
    paint(color, [&](u8g2_t* ctx) {
      u8g2_DrawCircle(ctx, x, y, r, U8G2_DRAW_ALL);
    });
  }

  void fillCircle(int16_t x, int16_t y, int16_t r, UiColor color) override {
    paint(color, [&](u8g2_t* ctx) {
      u8g2_DrawDisc(ctx, x, y, r, U8G2_DRAW_ALL);
    });
  }

  void text(int16_t x, int16_t baselineY, const char* utf8, UiFont font,
            UiColor color) override {
    paint(color, [&](u8g2_t* ctx) {
      u8g2_SetFont(ctx, fontFor(font));
      u8g2_DrawUTF8(ctx, x, baselineY, utf8);
    });
  }

  int16_t textWidth(const char* utf8, UiFont font) override {
    u8g2_SetFont(&black_.context, fontFor(font));
    return (int16_t)u8g2_GetUTF8Width(&black_.context, utf8);
  }

  void glyph(int16_t x, int16_t baselineY, uint16_t codepoint, UiFont font,
             UiColor color) override {
    paint(color, [&](u8g2_t* ctx) {
      u8g2_SetFont(ctx, fontFor(font));
      u8g2_DrawGlyph(ctx, x, baselineY, codepoint);
    });
  }

  void writePpm(const char* path) const {
    FILE* file = fopen(path, "wb");
    if (!file) {
      fprintf(stderr, "cannot write %s\n", path);
      return;
    }
    fprintf(file, "P6\n%d %d\n255\n", kWidth, kHeight);
    for (int y = 0; y < kHeight; y++) {
      const uint8_t* blackRow = black_.buffer + (y / 8) * kStride;
      const uint8_t* redRow = red_.buffer + (y / 8) * kStride;
      uint8_t bit = (uint8_t)(1u << (y & 7));
      for (int x = 0; x < kWidth; x++) {
        bool black = (blackRow[x] & bit) != 0;
        bool red = (redRow[x] & bit) != 0;
        uint8_t rgb[3];
        if (red) {
          rgb[0] = 198;
          rgb[1] = 28;
          rgb[2] = 28;
        } else if (black) {
          rgb[0] = 18;
          rgb[1] = 18;
          rgb[2] = 18;
        } else {
          rgb[0] = 246;
          rgb[1] = 244;
          rgb[2] = 238;
        }
        fwrite(rgb, 1, 3, file);
      }
    }
    fclose(file);
  }

 private:
  template <typename Fn>
  void paint(UiColor color, Fn fn) {
    if (color == UI_WHITE) {
      u8g2_SetDrawColor(&black_.context, 0);
      fn(&black_.context);
      u8g2_SetDrawColor(&red_.context, 0);
      fn(&red_.context);
    } else {
      u8g2_t* context = (color == UI_RED) ? &red_.context : &black_.context;
      u8g2_SetDrawColor(context, 1);
      fn(context);
    }
  }

  Layer black_;
  Layer red_;
};

WeatherView makeClearDay() {
  WeatherView view;
  strcpy(view.city, "柳州");
  strcpy(view.date, "12月6日 周六");
  strcpy(view.description, "晴");
  strcpy(view.sunrise, "07:12");
  strcpy(view.sunset, "17:55");
  strcpy(view.updated, "14:20");
  strcpy(view.source, "Open-Meteo");
  view.temp = 23;
  view.feels = 24;
  view.hi = 26;
  view.lo = 17;
  view.humidity = 79;
  view.windDirection = 179;
  view.windLevel = 4;
  view.todayRain = 20;
  view.uv = 3;
  view.pressure = 1007;
  view.aqi = 39;
  view.aqiValid = true;
  view.indoorValid = true;
  view.indoorTemp = 21;
  view.indoorHumidity = 42;
  view.code = 0;
  view.isDay = true;
  view.sunriseMin = 7 * 60 + 12;
  view.sunsetMin = 17 * 60 + 55;
  view.nowMin = 14 * 60 + 20;

  view.hourlyCount = 12;
  const int hours[12] = {14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 0, 1};
  const int temps[12] = {23, 24, 24, 23, 22, 21, 20, 19, 19, 18, 18, 19};
  const int rain[12] = {0, 0, 10, 20, 20, 10, 0, 0, 0, 0, 0, 0};
  for (int i = 0; i < 12; i++) {
    view.hourly[i].hour = (uint8_t)hours[i];
    view.hourly[i].temp = (int16_t)temps[i];
    view.hourly[i].rain = (uint8_t)rain[i];
  }

  view.dailyCount = 3;
  view.daily[0] = {1, 3, 25, 17, 20};
  view.daily[1] = {2, 0, 27, 18, 0};
  view.daily[2] = {3, 61, 24, 16, 55};
  return view;
}

WeatherView makeRainNight() {
  WeatherView view = makeClearDay();
  strcpy(view.date, "12月7日 周一");
  strcpy(view.description, "小雨");
  strcpy(view.sunrise, "07:13");
  strcpy(view.sunset, "17:56");
  strcpy(view.updated, "21:10");
  view.temp = 18;
  view.feels = 17;
  view.hi = 21;
  view.lo = 15;
  view.humidity = 92;
  view.windDirection = 45;
  view.windLevel = 3;
  view.todayRain = 85;
  view.uv = 1;
  view.pressure = 1002;
  view.aqi = 128;
  view.code = 61;
  view.isDay = false;
  view.indoorValid = true;
  view.indoorTemp = 24;
  view.indoorHumidity = 55;
  view.sunriseMin = 7 * 60 + 13;
  view.sunsetMin = 17 * 60 + 56;
  view.nowMin = 21 * 60 + 10;

  const int hours[12] = {21, 22, 23, 0, 1, 2, 3, 4, 5, 6, 7, 8};
  const int temps[12] = {18, 18, 17, 17, 16, 16, 15, 16, 17, 18, 19, 19};
  const int rain[12] = {80, 85, 90, 70, 60, 50, 40, 30, 20, 20, 10, 10};
  for (int i = 0; i < 12; i++) {
    view.hourly[i].hour = (uint8_t)hours[i];
    view.hourly[i].temp = (int16_t)temps[i];
    view.hourly[i].rain = (uint8_t)rain[i];
  }

  view.daily[0] = {1, 61, 21, 15, 85};
  view.daily[1] = {2, 80, 23, 16, 60};
  view.daily[2] = {3, 3, 25, 17, 20};
  return view;
}

WeatherView makeSnow() {
  WeatherView view = makeClearDay();
  strcpy(view.date, "1月18日 周日");
  strcpy(view.description, "小雪");
  strcpy(view.sunrise, "07:30");
  strcpy(view.sunset, "17:10");
  strcpy(view.updated, "08:05");
  view.temp = -2;
  view.feels = -5;
  view.hi = 0;
  view.lo = -6;
  view.humidity = 85;
  view.windDirection = 315;
  view.windLevel = 4;
  view.todayRain = 70;
  view.uv = 1;
  view.pressure = 1015;
  view.aqi = 22;
  view.code = 71;
  view.isDay = true;
  view.indoorValid = false;  // 传感器未接时的兜底样式
  view.sunriseMin = 7 * 60 + 30;
  view.sunsetMin = 17 * 60 + 10;
  view.nowMin = 8 * 60 + 5;

  const int hours[12] = {8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19};
  const int temps[12] = {-2, -1, 0, 1, 2, 2, 1, 0, -1, -2, -3, -4};
  const int rain[12] = {70, 70, 60, 50, 40, 30, 30, 20, 20, 10, 10, 0};
  for (int i = 0; i < 12; i++) {
    view.hourly[i].hour = (uint8_t)hours[i];
    view.hourly[i].temp = (int16_t)temps[i];
    view.hourly[i].rain = (uint8_t)rain[i];
  }

  view.daily[0] = {1, 71, 0, -6, 70};
  view.daily[1] = {2, 3, 2, -4, 30};
  view.daily[2] = {3, 45, 3, -3, 10};
  return view;
}

WeatherView makeThunderExtreme() {
  WeatherView view = makeClearDay();
  strcpy(view.date, "7月22日 周二");
  strcpy(view.description, "雷暴冰雹");
  strcpy(view.sunrise, "06:02");
  strcpy(view.sunset, "19:28");
  strcpy(view.updated, "15:40");
  view.temp = 38;
  view.feels = 42;
  view.hi = 40;
  view.lo = 30;
  view.humidity = 68;
  view.windDirection = 225;
  view.windLevel = 6;
  view.todayRain = 100;
  view.uv = 9;
  view.pressure = 992;
  view.aqi = 320;
  view.code = 99;
  view.isDay = true;
  view.sunriseMin = 6 * 60 + 2;
  view.sunsetMin = 19 * 60 + 28;
  view.nowMin = 15 * 60 + 40;

  const int hours[12] = {15, 16, 17, 18, 19, 20, 21, 22, 23, 0, 1, 2};
  const int temps[12] = {38, 39, 40, 38, 36, 34, 32, 31, 30, 30, 29, 29};
  const int rain[12] = {100, 100, 90, 80, 70, 60, 50, 40, 30, 30, 20, 20};
  for (int i = 0; i < 12; i++) {
    view.hourly[i].hour = (uint8_t)hours[i];
    view.hourly[i].temp = (int16_t)temps[i];
    view.hourly[i].rain = (uint8_t)rain[i];
  }

  view.daily[0] = {1, 99, 40, 30, 100};
  view.daily[1] = {2, 95, 37, 28, 80};
  view.daily[2] = {3, 80, 35, 27, 60};
  return view;
}

struct Scenario {
  const char* name;
  WeatherView (*make)();
  const char* status;
};

const Scenario kScenarios[] = {
    {"clear-day", makeClearDay, "实时"},
    {"rain-night", makeRainNight, "实时"},
    {"snow", makeSnow, "实时"},
    {"thunder-extreme", makeThunderExtreme, "缓存"},
};

void renderScenario(const Scenario& scenario, const std::string& outputDir) {
  PreviewCanvas canvas;
  WeatherView view = scenario.make();
  view.stale = strcmp(scenario.status, "实时") != 0;
  renderWeatherPage(canvas, view);
  std::string path = outputDir + "/" + scenario.name + ".ppm";
  canvas.writePpm(path.c_str());
  printf("%s -> %s\n", scenario.name, path.c_str());
}

}  // namespace

int main(int argc, char** argv) {
  std::string outputDir = ".";
  std::string only;
  for (int i = 1; i < argc; i++) {
    if (strcmp(argv[i], "--out") == 0 && i + 1 < argc) {
      outputDir = argv[++i];
    } else if (strcmp(argv[i], "--scenario") == 0 && i + 1 < argc) {
      only = argv[++i];
    }
  }

  for (const Scenario& scenario : kScenarios) {
    if (!only.empty() && only != scenario.name) continue;
    renderScenario(scenario, outputDir);
  }
  return 0;
}
