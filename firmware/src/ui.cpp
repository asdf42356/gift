#include "ui.h"

#include <GxEPD2_3C.h>
#include <U8g2_for_Adafruit_GFX.h>
#include <math.h>

#include "weather_view.h"

// v0.1 pin map: CS=8, DC=9, RST=10, BUSY=13, SCK=12, MOSI=11
static const int8_t EPD_CS = 8;
static const int8_t EPD_DC = 9;
static const int8_t EPD_RST = 10;
static const int8_t EPD_BUSY = 13;

using EpdDisplay =
    GxEPD2_3C<GxEPD2_420c_GDEY042Z98, GxEPD2_420c_GDEY042Z98::HEIGHT>;

EpdDisplay display(
    GxEPD2_420c_GDEY042Z98(EPD_CS, EPD_DC, EPD_RST, EPD_BUSY));

static U8G2_FOR_ADAFRUIT_GFX u8g2;

static const uint8_t* FONT_SMALL = u8g2_font_wqy12_t_gb2312;
static const uint8_t* FONT_LABEL = u8g2_font_wqy13_t_gb2312;
static const uint8_t* FONT_NORMAL = u8g2_font_wqy16_t_gb2312;
static const uint8_t* FONT_TEMP = u8g2_font_fub42_tn;
static const uint8_t* FONT_MEDIUM = u8g2_font_fub30_tn;
static const uint8_t* FONT_TEMP_MED = u8g2_font_fub14_tn;
static const uint8_t* FONT_NUM_SMALL = u8g2_font_fub11_tn;
static const uint8_t* FONT_ICON_16 = u8g2_font_open_iconic_weather_2x_t;
static const uint8_t* FONT_ICON_32 = u8g2_font_open_iconic_weather_4x_t;
static const uint8_t* FONT_ICON_48 = u8g2_font_open_iconic_weather_6x_t;

static const uint8_t* fontFor(UiFont font) {
  switch (font) {
    case UI_FONT_SMALL:
      return FONT_SMALL;
    case UI_FONT_LABEL:
      return FONT_LABEL;
    case UI_FONT_BODY:
      return FONT_NORMAL;
    case UI_FONT_TEMP_BIG:
      return FONT_TEMP;
    case UI_FONT_TEMP_MED:
      return FONT_TEMP_MED;
    case UI_FONT_NUM_SMALL:
      return FONT_NUM_SMALL;
    case UI_FONT_ICON_16:
      return FONT_ICON_16;
    case UI_FONT_ICON_32:
      return FONT_ICON_32;
    case UI_FONT_ICON_48:
      return FONT_ICON_48;
  }
  return FONT_SMALL;
}

static uint16_t epdColor(UiColor color) {
  switch (color) {
    case UI_RED:
      return GxEPD_RED;
    case UI_WHITE:
      return GxEPD_WHITE;
    case UI_BLACK:
    default:
      return GxEPD_BLACK;
  }
}

static void textCN(int16_t x, int16_t y, const char* text, const uint8_t* font, uint16_t color) {
  u8g2.setFont(font);
  u8g2.setFontMode(1);  // setFont 每次都会重置为不透明模式，必须显式恢复
  u8g2.setForegroundColor(color);
  u8g2.setCursor(x, y);
  u8g2.print(text);
}

static int16_t widthCN(const char* text, const uint8_t* font) {
  u8g2.setFont(font);
  u8g2.setFontMode(1);
  return (int16_t)u8g2.getUTF8Width(text);
}

static void textCNRight(int16_t right, int16_t y, const char* text,
                        const uint8_t* font, uint16_t color) {
  textCN(right - widthCN(text, font), y, text, font, color);
}

static String truncateUtf8(const String& text, size_t maxChars) {
  size_t chars = 0;
  size_t i = 0;
  while (i < text.length() && chars < maxChars) {
    uint8_t c = (uint8_t)text[i];
    size_t len = (c < 0x80) ? 1 : (c < 0xE0) ? 2 : (c < 0xF0) ? 3 : 4;
    i += len;
    chars++;
  }
  return text.substring(0, i);
}

static String formatDateCN(time_t t) {
  if (t < 1700000000) {
    return "示例数据";
  }
  struct tm timeinfo;
  localtime_r(&t, &timeinfo);
  static const char* weekdays[] = {"周日", "周一", "周二", "周三", "周四", "周五", "周六"};
  char buf[32];
  snprintf(buf, sizeof(buf), "%d月%d日 %s",
           timeinfo.tm_mon + 1, timeinfo.tm_mday, weekdays[timeinfo.tm_wday]);
  return String(buf);
}

class EpdCanvas : public WeatherCanvas {
 public:
  explicit EpdCanvas(U8G2_FOR_ADAFRUIT_GFX& gfx) : gfx_(gfx) {}

  void fillScreen(UiColor color) override {
    display.fillScreen(epdColor(color));
  }
  void drawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1,
                UiColor color) override {
    display.drawLine(x0, y0, x1, y1, epdColor(color));
  }
  void drawRect(int16_t x, int16_t y, int16_t w, int16_t h,
                UiColor color) override {
    display.drawRect(x, y, w, h, epdColor(color));
  }
  void fillRect(int16_t x, int16_t y, int16_t w, int16_t h,
                UiColor color) override {
    display.fillRect(x, y, w, h, epdColor(color));
  }
  void drawCircle(int16_t x, int16_t y, int16_t r, UiColor color) override {
    display.drawCircle(x, y, r, epdColor(color));
  }
  void fillCircle(int16_t x, int16_t y, int16_t r, UiColor color) override {
    display.fillCircle(x, y, r, epdColor(color));
  }
  void text(int16_t x, int16_t baselineY, const char* utf8, UiFont font,
            UiColor color) override {
    gfx_.setFont(fontFor(font));
    gfx_.setFontMode(1);  // setFont 每次都会重置为不透明模式
    gfx_.setForegroundColor(epdColor(color));
    gfx_.setCursor(x, baselineY);
    gfx_.print(utf8);
  }
  int16_t textWidth(const char* utf8, UiFont font) override {
    gfx_.setFont(fontFor(font));
    gfx_.setFontMode(1);
    return (int16_t)gfx_.getUTF8Width(utf8);
  }
  void glyph(int16_t x, int16_t baselineY, uint16_t codepoint, UiFont font,
             UiColor color) override {
    gfx_.setFont(fontFor(font));
    gfx_.setFontMode(1);
    gfx_.setForegroundColor(epdColor(color));
    gfx_.drawGlyph(x, baselineY, codepoint);
  }

 private:
  U8G2_FOR_ADAFRUIT_GFX& gfx_;
};

static int roundValue(float value) {
  return isnan(value) ? 0 : (int)lroundf(value);
}

static uint8_t beaufortLevel(float kmh) {
  if (isnan(kmh) || kmh < 1.0f) return 0;
  if (kmh < 6.0f) return 1;
  if (kmh < 12.0f) return 2;
  if (kmh < 20.0f) return 3;
  if (kmh < 29.0f) return 4;
  if (kmh < 39.0f) return 5;
  if (kmh < 50.0f) return 6;
  if (kmh < 62.0f) return 7;
  if (kmh < 75.0f) return 8;
  if (kmh < 89.0f) return 9;
  if (kmh < 103.0f) return 10;
  if (kmh < 118.0f) return 11;
  return 12;
}

static void formatMinutes(int minutes, char* buffer, size_t length) {
  if (minutes < 0) {
    snprintf(buffer, length, "--:--");
    return;
  }
  snprintf(buffer, length, "%02d:%02d", minutes / 60, minutes % 60);
}

static WeatherView buildWeatherView(const WeatherData& data,
                                    const char* status,
                                    const IndoorData& indoor) {
  WeatherView view;
  String city = truncateUtf8(data.city, 6);
  snprintf(view.city, sizeof(view.city), "%s", city.c_str());
  String date = formatDateCN(data.updated);
  snprintf(view.date, sizeof(view.date), "%s", date.c_str());
  snprintf(view.description, sizeof(view.description), "%s",
           data.description.c_str());
  snprintf(view.source, sizeof(view.source), "Open-Meteo");

  formatMinutes(data.sunriseMin, view.sunrise, sizeof(view.sunrise));
  formatMinutes(data.sunsetMin, view.sunset, sizeof(view.sunset));

  if (data.updated >= 1700000000) {
    struct tm timeinfo;
    localtime_r(&data.updated, &timeinfo);
    snprintf(view.updated, sizeof(view.updated), "%02d:%02d", timeinfo.tm_hour,
             timeinfo.tm_min);
    view.nowMin = (int16_t)(timeinfo.tm_hour * 60 + timeinfo.tm_min);
  }

  view.temp = (int16_t)roundValue(data.temperature);
  view.feels = (int16_t)roundValue(data.apparent);
  view.hi = (int16_t)roundValue(data.tempMax);
  view.lo = (int16_t)roundValue(data.tempMin);
  view.humidity = (int16_t)roundValue(data.humidity);
  view.windDirection = (int16_t)data.windDirection;
  view.windLevel = beaufortLevel(data.windSpeed);
  view.todayRain = (int16_t)data.todayRain;
  view.uv = (int16_t)roundValue(data.uvIndex);
  view.pressure = (int16_t)roundValue(data.pressure);
  view.aqi = (int16_t)data.aqi;
  view.aqiValid = data.aqiValid;
  view.indoorValid = indoor.valid;
  if (indoor.valid) {
    view.indoorTemp = (int16_t)roundValue(indoor.temperature);
    int humidity = roundValue(indoor.humidity);
    if (humidity < 0) humidity = 0;
    if (humidity > 100) humidity = 100;
    view.indoorHumidity = (int16_t)humidity;
  }
  view.code = (int16_t)data.code;
  view.isDay = data.isDay;
  view.sunriseMin = (int16_t)data.sunriseMin;
  view.sunsetMin = (int16_t)data.sunsetMin;
  view.stale = strcmp(status, "实时") != 0;
  if (view.stale) {
    view.nowMin = -1;
  }

  view.hourlyCount = data.hourlyCount > 12 ? 12 : data.hourlyCount;
  for (uint8_t i = 0; i < view.hourlyCount; i++) {
    view.hourly[i].hour = data.hourly[i].hour;
    view.hourly[i].temp = data.hourly[i].temp;
    view.hourly[i].rain = data.hourly[i].rain;
  }
  // Keep the first graph point consistent with the big current temperature.
  if (view.hourlyCount > 0) {
    view.hourly[0].temp = view.temp;
  }

  view.dailyCount = data.dailyCount > 3 ? 3 : data.dailyCount;
  for (uint8_t i = 0; i < view.dailyCount; i++) {
    view.daily[i].weekday = data.daily[i].weekday;
    view.daily[i].code = data.daily[i].code;
    view.daily[i].hi = data.daily[i].hi;
    view.daily[i].lo = data.daily[i].lo;
    view.daily[i].rain = data.daily[i].rain;
  }
  return view;
}

static void drawStatusTag(const char* status, int16_t y) {
  bool live = String(status) == "实时";
  int16_t w = widthCN(status, FONT_SMALL) + 14;
  int16_t x = 388 - w;
  if (live) {
    display.fillRect(x, y, w, 18, GxEPD_RED);
    textCN(x + 7, y + 14, status, FONT_SMALL, GxEPD_WHITE);
  } else {
    display.drawRect(x, y, w, 18, GxEPD_BLACK);
    textCN(x + 7, y + 14, status, FONT_SMALL, GxEPD_BLACK);
  }
}

void uiBegin() {
  Serial.println("epd: init");
  display.init(115200, true, 2, false);
  display.setRotation(0);
  u8g2.begin(display);
  u8g2.setBackgroundColor(GxEPD_WHITE);
  Serial.println("epd: ready");
}

void uiDrawWeather(const WeatherData& data, const char* status,
                   const IndoorData& indoor) {
  WeatherView view = buildWeatherView(data, status, indoor);
  EpdCanvas canvas(u8g2);

  display.setFullWindow();
  display.firstPage();
  do {
    renderWeatherPage(canvas, view);
  } while (display.nextPage());
}

void uiDrawMessage(const String& title, const String& detail) {
  display.setFullWindow();
  display.firstPage();
  do {
    display.fillScreen(GxEPD_WHITE);
    display.drawRect(4, 4, display.width() - 8, display.height() - 8, GxEPD_BLACK);

    int16_t titleWidth = widthCN(title.c_str(), FONT_NORMAL);
    textCN((display.width() - titleWidth) / 2, 130, title.c_str(), FONT_NORMAL, GxEPD_BLACK);

    int16_t detailWidth = widthCN(detail.c_str(), FONT_SMALL);
    textCN((display.width() - detailWidth) / 2, 164, detail.c_str(), FONT_SMALL, GxEPD_BLACK);

    display.drawCircle(display.width() - 24, 24, 6, GxEPD_RED);
  } while (display.nextPage());
}

static String formatResetTime(uint32_t epoch) {
  if (epoch < 1700000000UL) {
    return "--:--";
  }
  if ((time_t)epoch < time(nullptr)) {
    return "已重置";
  }
  time_t value = (time_t)epoch;
  struct tm timeinfo;
  localtime_r(&value, &timeinfo);
  char buf[16];
  snprintf(buf, sizeof(buf), "%02d:%02d", timeinfo.tm_hour, timeinfo.tm_min);
  return String(buf);
}

static void formatTokens(uint64_t tokens, char* buf, size_t len) {
  if (tokens >= 1000000ULL) {
    snprintf(buf, len, "%.1fM tok", (double)tokens / 1000000.0);
  } else if (tokens >= 1000ULL) {
    snprintf(buf, len, "%.1fK tok", (double)tokens / 1000.0);
  } else {
    snprintf(buf, len, "%llu tok", (unsigned long long)tokens);
  }
}

static void drawUsedBar(int16_t x, int16_t y, int16_t w, int16_t h, float usedPercent) {
  display.drawRect(x, y, w, h, GxEPD_BLACK);
  int16_t fill = (int16_t)((w - 4) * usedPercent / 100.0f);
  if (fill > 0) {
    display.fillRect(x + 2, y + 2, fill, h - 4, usedPercent >= 80.0f ? GxEPD_RED : GxEPD_BLACK);
  }
}

static void drawCodexWindow(const TokenWindow& window, int16_t offset) {
  int16_t top = 70 + offset;

  textCN(12, top + 8, window.label.c_str(), FONT_SMALL, GxEPD_BLACK);
  char used[24];
  snprintf(used, sizeof(used), "已用 %d%%", (int)lroundf(window.usedPercent));
  textCNRight(388, top + 8, used, FONT_SMALL, GxEPD_BLACK);

  drawUsedBar(12, top + 16, 376, 10, window.usedPercent);

  char remaining[16];
  snprintf(remaining, sizeof(remaining), "%d", (int)lroundf(window.remainingPercent));
  textCN(12, top + 58, remaining, FONT_MEDIUM, GxEPD_BLACK);
  int16_t remainingWidth = widthCN(remaining, FONT_MEDIUM);
  textCN(12 + remainingWidth + 2, top + 58, "%", FONT_NORMAL, GxEPD_BLACK);
  textCN(12 + remainingWidth + 28, top + 58, "剩余", FONT_SMALL, GxEPD_BLACK);

  String reset = "重置 " + formatResetTime(window.resetsAt);
  textCNRight(388, top + 58, reset.c_str(), FONT_SMALL, GxEPD_BLACK);
}

void uiDrawToken(const TokenSnapshot& snapshot, bool bridgeOnline) {
  const TokenProvider* deepseek = tokenFind(snapshot, "deepseek");

  const char* status = "离线";
  if (bridgeOnline && deepseek) {
    if (deepseek->state == "live") {
      status = "实时";
    } else if (deepseek->state == "unconfigured") {
      status = "未配置";
    } else {
      status = "查询失败";
    }
  }

  display.setFullWindow();
  display.firstPage();
  do {
    display.fillScreen(GxEPD_WHITE);

    textCN(12, 28, "DEEPSEEK", FONT_NORMAL, GxEPD_BLACK);
    drawStatusTag(status, 10);
    display.drawFastHLine(12, 36, 376, GxEPD_BLACK);

    int16_t labelWidth = widthCN("账户余额", FONT_NORMAL);
    textCN((display.width() - labelWidth) / 2, 82, "账户余额", FONT_NORMAL, GxEPD_BLACK);

    if (deepseek && deepseek->balanceAvailable) {
      int16_t currencyWidth = widthCN("CNY", FONT_SMALL);
      textCN((display.width() - currencyWidth) / 2, 112, "CNY", FONT_SMALL, GxEPD_BLACK);

      const char* amount = deepseek->balanceTotal.c_str();
      int16_t amountWidth = widthCN(amount, FONT_TEMP);
      textCN((display.width() - amountWidth) / 2, 166, amount, FONT_TEMP, GxEPD_BLACK);

      String topup = "充值余额 " + deepseek->balanceToppedUp;
      String granted = "赠送余额 " + deepseek->balanceGranted;
      int16_t topupWidth = widthCN(topup.c_str(), FONT_SMALL);
      int16_t grantedWidth = widthCN(granted.c_str(), FONT_SMALL);
      textCN((display.width() - topupWidth) / 2, 206, topup.c_str(), FONT_SMALL, GxEPD_BLACK);
      textCN((display.width() - grantedWidth) / 2, 228, granted.c_str(), FONT_SMALL, GxEPD_BLACK);
    } else {
      String title = (deepseek && deepseek->state == "unconfigured") ? "未配置 API key" : "余额查询失败";
      int16_t titleWidth = widthCN(title.c_str(), FONT_NORMAL);
      textCN((display.width() - titleWidth) / 2, 146, title.c_str(), FONT_NORMAL, GxEPD_BLACK);
      textCN(16, 178, "请在主机 config/local/deepseek-key 配置", FONT_SMALL, GxEPD_BLACK);
    }

    display.drawFastHLine(12, 244, 376, GxEPD_BLACK);
    textCN(12, 272, "api.deepseek.com/user/balance", FONT_SMALL, GxEPD_BLACK);

    time_t now = time(nullptr);
    if (now > 1700000000) {
      struct tm timeinfo;
      localtime_r(&now, &timeinfo);
      char updated[32];
      snprintf(updated, sizeof(updated), "更新 %02d:%02d", timeinfo.tm_hour, timeinfo.tm_min);
      textCNRight(388, 272, updated, FONT_SMALL, GxEPD_BLACK);
    }

    textCN(12, 294, "余额变动后 5 分钟内更新", FONT_SMALL, GxEPD_BLACK);
  } while (display.nextPage());
}
